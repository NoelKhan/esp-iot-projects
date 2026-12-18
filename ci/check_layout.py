#!/usr/bin/env python3
"""Static checks that need no toolchain.

- every project folder (a folder with platformio.ini) has src/main.cpp, a README.md,
  setup() and loop(), and a default_envs line;
- every project is listed in projects.txt and every line of projects.txt exists;
- no sketch carries what looks like a real Wi-Fi password, API key or token.

Exit code 1 on any failure.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# Values that are clearly placeholders are fine; anything else in a credential slot fails.
PLACEHOLDER = re.compile(
    r"^(|your[_\- a-z0-9]*|YOUR[_A-Z0-9]*|xxx+|XXX+|<.*>|changeme|password|ssid|"
    r"my[_\-]?\w*|secret_\w*|\w*_pass(word)?|example\w*|test\w*|esp32\w*|esp8266\w*|admin|12345678|\*+|\.\.\.)$",
    re.IGNORECASE,
)
CRED_ASSIGN = re.compile(
    r"""(?ix)
    \b(?:const\s+)?(?:char\s*\*?\s*|String\s+|\#define\s+)
    (?P<name>\w*(?:ssid|pass(?:word)?|api_?key|token|secret|auth)\w*)
    (?:\s*\[\s*\])?\s*=?\s*"(?P<value>[^"]*)"
    """
)
KEY_SHAPES = [
    re.compile(r"AKIA[0-9A-Z]{16}"),  # AWS access key id
    re.compile(r"AIza[0-9A-Za-z_\-]{35}"),  # Google API key
    re.compile(r"\b\d{8,10}:[A-Za-z0-9_\-]{35}\b"),  # Telegram bot token
    re.compile(r"-----BEGIN (?:RSA |EC )?PRIVATE KEY-----\n[A-Za-z0-9+/]"),
]


def projects() -> list[Path]:
    return sorted(p.parent for p in ROOT.glob("[0-9][0-9]-*/*/platformio.ini"))


def check_project(p: Path) -> list[str]:
    rel = p.relative_to(ROOT)
    errs = []
    main = p / "src" / "main.cpp"
    if not main.exists():
        return [f"{rel}: missing src/main.cpp"]
    if not (p / "README.md").exists():
        errs.append(f"{rel}: missing README.md")
    ini = (p / "platformio.ini").read_text()
    if "default_envs" not in ini:
        errs.append(f"{rel}: platformio.ini has no default_envs")
    src = main.read_text(errors="replace")
    if "void setup(" not in src or "void loop(" not in src:
        errs.append(f"{rel}: main.cpp lacks setup() or loop()")
    return errs


def check_secrets() -> list[str]:
    errs = []
    for f in sorted(ROOT.glob("[0-9][0-9]-*/*/**/*")):
        if f.suffix not in {".cpp", ".h", ".hpp", ".ino", ".ini", ".json", ".toml"} or ".pio" in f.parts:
            continue
        text = f.read_text(errors="replace")
        rel = f.relative_to(ROOT)
        for m in CRED_ASSIGN.finditer(text):
            value = m.group("value").strip()
            if not PLACEHOLDER.match(value) and len(value) >= 6 and " " not in value:
                errs.append(f"{rel}: {m.group('name')} looks like a real value; use a placeholder")
        for shape in KEY_SHAPES:
            if shape.search(text):
                errs.append(f"{rel}: contains something shaped like a real key ({shape.pattern[:20]}...)")
    return errs


def main() -> int:
    found = projects()
    errs: list[str] = []
    for p in found:
        errs += check_project(p)
    listed = [
        line.split("#")[0].strip()
        for line in (ROOT / "projects.txt").read_text().splitlines()
        if line.split("#")[0].strip()
    ]
    on_disk = {str(p.relative_to(ROOT)) for p in found}
    for name in sorted(on_disk - set(listed)):
        errs.append(f"{name}: not listed in projects.txt")
    for name in sorted(set(listed) - on_disk):
        errs.append(f"projects.txt: {name} does not exist")
    errs += check_secrets()
    for e in errs:
        print(f"FAIL {e}")
    print(f"{len(found)} projects, {len(errs)} problem(s)")
    return 1 if errs else 0


if __name__ == "__main__":
    sys.exit(main())

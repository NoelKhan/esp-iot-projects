#!/usr/bin/env python3
"""
ESP IoT Projects - Health Check & Validation Tool
Scans all projects for completeness and common issues
"""

import os
from pathlib import Path
from collections import defaultdict

BASE_DIR = Path(os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")))


def check_project(project_path):
    """Validate a single project and return issues"""
    issues = []

    # Required files
    pio_file = project_path / "platformio.ini"
    main_cpp = project_path / "src" / "main.cpp"
    readme = project_path / "README.md"

    if not pio_file.exists():
        issues.append("❌ Missing platformio.ini")
        return issues

    if not main_cpp.exists():
        issues.append("❌ Missing src/main.cpp")

    if not readme.exists():
        issues.append("⚠️ Missing README.md")

    # Check platformio.ini content
    pio_content = pio_file.read_text()

    # Check for ESP32-CAM support
    if "esp32cam" not in pio_content and "cam" in project_path.name.lower():
        issues.append("⚠️ Camera project missing esp32cam board")

    # Check for any board definition
    if "[env:" not in pio_content:
        issues.append("❌ No board environment defined")

    # Check for monitor speed
    if "monitor_speed" not in pio_content:
        issues.append("ℹ️ No monitor_speed set (defaults to 9600)")

    # Check main.cpp if exists
    if main_cpp.exists():
        cpp_content = main_cpp.read_text()

        # Check for setup and loop functions (handle void variants)
        if "void setup(" not in cpp_content:
            issues.append("❌ Missing setup() function")
        if "void loop(" not in cpp_content:
            issues.append("❌ Missing loop() function")

        # Check for common credentials that need updating
        if "YOUR_WIFI_SSID" in cpp_content or "your-ssid" in cpp_content:
            pass  # Expected placeholder - not an issue
        # Removed false positive check for empty credentials

        # Check for Serial.begin
        if "Serial.begin" not in cpp_content and "Serial.print" in cpp_content:
            issues.append("⚠️ Serial.print used but Serial.begin not found")

    return issues


def analyze_category(category_path):
    """Analyze all projects in a category"""
    stats = {"total": 0, "healthy": 0, "issues": defaultdict(int)}

    for item in category_path.iterdir():
        if item.is_dir() and (item / "platformio.ini").exists():
            stats["total"] += 1
            issues = check_project(item)

            if not issues:
                stats["healthy"] += 1
            else:
                for issue in issues:
                    stats["issues"][issue] += 1

    return stats


def main():
    print("🔍 ESP IoT Projects Health Check")
    print("=" * 60)
    print()

    total_projects = 0
    total_healthy = 0
    all_issues = defaultdict(int)
    category_stats = {}

    # Analyze each category
    for item in sorted(BASE_DIR.iterdir()):
        if item.is_dir() and not item.name.startswith(".") and item.name not in ["docs", "tools"]:
            stats = analyze_category(item)
            if stats["total"] > 0:
                category_stats[item.name] = stats
                total_projects += stats["total"]
                total_healthy += stats["healthy"]
                for issue, count in stats["issues"].items():
                    all_issues[issue] += count

    # Print summary
    print("📊 OVERALL SUMMARY")
    print("-" * 40)
    print(f"Total Projects:  {total_projects}")
    print(f"Healthy:         {total_healthy} ({100*total_healthy//total_projects}%)")
    print(f"With Issues:     {total_projects - total_healthy}")
    print()

    # Print category breakdown
    print("📁 BY CATEGORY")
    print("-" * 40)
    for cat, stats in sorted(category_stats.items()):
        health = "✅" if stats["healthy"] == stats["total"] else "⚠️"
        print(f"{health} {cat}: {stats['healthy']}/{stats['total']} healthy")
    print()

    # Print issue summary
    if all_issues:
        print("🔧 ISSUES FOUND")
        print("-" * 40)
        for issue, count in sorted(all_issues.items(), key=lambda x: -x[1]):
            print(f"  {issue}: {count} project(s)")
    else:
        print("✅ All projects are healthy!")

    print()
    print("=" * 60)
    print("Run complete!")


if __name__ == "__main__":
    main()

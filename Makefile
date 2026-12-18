# Build-only helpers. PlatformIO goes into ./.venv; see README "Build a project".
.PHONY: help setup build check check-fast sims clean

PIO ?= .venv/bin/pio
P ?= 01-beginner/blink-led

help:
	@echo "make setup               create .venv with PlatformIO and the simulation deps"
	@echo "make build P=<folder>    compile one project (default env)"
	@echo "make check-fast          ci/run.sh --fast (about 10 projects)"
	@echo "make check               ci/run.sh (every project in projects.txt)"
	@echo "make sims                run the Python simulations"
	@echo "make clean               delete build output and CI reports"

setup:
	python3 -m venv .venv
	.venv/bin/pip install --upgrade pip platformio -r python-simulation/requirements.txt

build:
	$(PIO) run -d $(P)

check:
	bash ci/run.sh

check-fast:
	bash ci/run.sh --fast

sims:
	mkdir -p .data/sim && cd .data/sim && for f in ../../python-simulation/*.py; do MPLBACKEND=Agg ../../.venv/bin/python $$f || exit 1; done

clean:
	find . -path ./.venv -prune -o -type d -name .pio -prune -exec rm -rf {} +
	rm -rf .data

PYTHON ?= python3
BUNDLE ?= Games_RO/44444
.PHONY: all desktop check clean
all: desktop
desktop:
	bash tools/build_emulator.sh
check:
	$(PYTHON) -m unittest discover -s tests -p 'test_emulator*.py'
clean:
	rm -rf build

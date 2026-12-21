.PHONY: build test
build:
	python3 windows/build.py
test:
	gcc -O2 -ffunction-sections -Wl,--gc-sections windows/overlay_test.c -o /tmp/eido-alpha
	/tmp/eido-alpha
	gcc -O2 -ffunction-sections -Wl,--gc-sections windows/wire_test.c -o /tmp/eido-wire
	/tmp/eido-wire
	gcc -std=c11 -O2 test.c -o /tmp/eido-test
	/tmp/eido-test
	node site/test.mjs
	node site/view.test.mjs

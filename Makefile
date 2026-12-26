WASM = build/achuma.wasm
all: web/index.html
$(WASM): src/achuma.c
	mkdir -p build
	clang --target=wasm32 -O2 -std=c11 -Wall -Wextra -Werror -Wdouble-promotion -fno-builtin -nostdlib -ffreestanding -Wl,--no-entry -Wl,-z,stack-size=16384 -Wl,--export-memory -o $@ $<
web/index.html: $(WASM) web/page.html web/mk.py
	python3 web/mk.py
test: $(WASM)
	node tests/engine.mjs
.PHONY: all test

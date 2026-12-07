CC ?= cc
CFLAGS ?= -O2 -g
WARN = -std=c11 -Wall -Wextra -Wpedantic
MODEL = src/game.c src/pipes.c src/record.c
RAYLIB_DIR ?= .deps/raylib-5.5_linux_amd64
RAYLIB = $(RAYLIB_DIR)/lib/libraylib.a
LDLIBS = -lm -ldl -lpthread -lrt -lX11

.PHONY: all run deps test sanitize clean
all: build/piper
build:
	mkdir -p $@
build/piper: src/main.c src/view.c $(MODEL) $(wildcard src/*.h) $(RAYLIB) | build
	$(CC) $(WARN) $(CFLAGS) -I$(RAYLIB_DIR)/include $(filter %.c,$^) $(RAYLIB) $(LDLIBS) -o $@
deps: $(RAYLIB)
$(RAYLIB):
	mkdir -p .deps
	curl -fL https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_linux_amd64.tar.gz -o .deps/raylib.tar.gz
	echo '3d95ef03d5b38dfa55c0a16ca122d382134b078f0e5b270b52fe7eae0549c000  .deps/raylib.tar.gz' | sha256sum -c -
	tar -xzf .deps/raylib.tar.gz -C .deps
run: all
	./build/piper
build/check: tests/check.c $(MODEL) src/model.h src/record.h | build
	$(CC) $(WARN) $(CFLAGS) -Isrc $(filter %.c,$^) -lm -o $@
test: build/check
	./build/check
sanitize: | build
	$(CC) $(WARN) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Isrc tests/check.c $(MODEL) -lm -o build/check-asan
	ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./build/check-asan
clean:
	$(RM) -r build

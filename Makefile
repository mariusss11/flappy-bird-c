CC ?= cc
CFLAGS ?= -O2 -g
WARN = -std=c11 -Wall -Wextra -Wpedantic
MODEL = src/game.c src/pipes.c src/record.c src/flight.c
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
build/check: tests/check.c $(MODEL) $(wildcard src/*.h) | build
	$(CC) $(WARN) $(CFLAGS) -Isrc $(filter %.c,$^) -lm -o $@
test: build/check
	./build/check
sanitize: | build
	$(CC) $(WARN) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Isrc tests/check.c $(MODEL) -lm -o build/check-asan
	ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ./build/check-asan
clean:
	$(RM) -r build

VERSION := $(strip $(file <VERSION))
PACKAGE = piper-$(VERSION)-linux-amd64
RELEASE_DIR = build/release-$(VERSION)
DOCKER ?= docker --context default
IMAGE = ghcr.io/mariusss11/flappy-bird-c

.PHONY: release release-image release-version
release-version:
	@echo "$(VERSION)" | grep -Ex 'v[0-9]+\.[0-9]+\.[0-9]+'
	@for guide in README.md RUN.md; do \
		grep -Fq '$(IMAGE):$(VERSION)' "$$guide" && ! grep -Fq ':latest' "$$guide" || \
		{ echo "Pin the release image to $(VERSION) in $$guide"; exit 1; }; \
	done

release: release-version all test
	mkdir -p $(RELEASE_DIR)/$(PACKAGE)
	install -m 755 build/piper $(RELEASE_DIR)/$(PACKAGE)/piper
	install -m 644 README.md RUN.md $(RELEASE_DIR)/$(PACKAGE)/
	install -m 644 $(RAYLIB_DIR)/LICENSE $(RELEASE_DIR)/$(PACKAGE)/RAYLIB-LICENSE
	cd $(RELEASE_DIR) && tar -czf $(PACKAGE).tar.gz $(PACKAGE)
	cd $(RELEASE_DIR) && sha256sum $(PACKAGE).tar.gz > SHA256SUMS

release-image: release-version
	$(DOCKER) build --platform linux/amd64 --label org.opencontainers.image.version=$(VERSION) -t $(IMAGE):$(VERSION) .
	$(DOCKER) run --rm $(IMAGE):$(VERSION) check

.PHONY: release-image-archive
release-image-archive: release-image
	mkdir -p $(RELEASE_DIR)
	$(DOCKER) image save --output $(RELEASE_DIR)/piper-$(VERSION)-docker.tar $(IMAGE):$(VERSION)
	cd $(RELEASE_DIR) && sha256sum piper-$(VERSION)-docker.tar > piper-$(VERSION)-docker.tar.sha256

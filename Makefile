.PHONY: all build test clean
BUILD ?= build
all: build
build:
	@cmake -S . -B $(BUILD) -DCMAKE_BUILD_TYPE=Release
	@cmake --build $(BUILD) --parallel
test: build
	@ctest --test-dir $(BUILD) --output-on-failure
clean:
	rm -rf $(BUILD)

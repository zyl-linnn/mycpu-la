BUILD_DIR := build
CMAKE ?= cmake

.PHONY: all configure build run clean test

all: build

configure:
	$(CMAKE) -S . -B $(BUILD_DIR)

build: configure
	$(CMAKE) --build $(BUILD_DIR)

run: build
	$(BUILD_DIR)/mycpu_la --help

test:
	pwsh -ExecutionPolicy Bypass -File tests/scripts/run_all.ps1

clean:
	$(CMAKE) -E rm -rf $(BUILD_DIR)

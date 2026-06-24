CXX ?= g++
BUILD_DIR ?= build-make
export CCACHE_DISABLE ?= 1

CPPFLAGS ?= -Iinclude -Itests
CXXFLAGS ?= -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic
LDFLAGS ?= -pthread
LDLIBS ?=

APP := $(BUILD_DIR)/bin/mandelbrot
TESTS := $(BUILD_DIR)/bin/mandelbrot_tests
PERFORMANCE_TESTS := $(BUILD_DIR)/bin/mandelbrot_performance_tests
FILESYSTEM_LIBS_FILE := $(BUILD_DIR)/filesystem_libs.mk

CORE_SRC := src/mandelbrot.cpp
APP_SRC := src/main.cpp
TEST_SRC := \
	tests/test_main.cpp \
	tests/test_calculation.cpp \
	tests/test_output.cpp \
	tests/test_pixel.cpp \
	tests/test_tasks.cpp \
	tests/test_timing.cpp
PERFORMANCE_SRC := benchmarks/performance_tests.cpp

CORE_OBJ := $(BUILD_DIR)/obj/src/mandelbrot.o
APP_OBJ := $(BUILD_DIR)/obj/src/main.o
TEST_OBJ := $(patsubst %.cpp,$(BUILD_DIR)/obj/%.o,$(TEST_SRC))
PERFORMANCE_OBJ := $(BUILD_DIR)/obj/benchmarks/performance_tests.o

.PHONY: all debug run test performance benchmark plots image clean help

all: $(APP)

debug:
	$(MAKE) BUILD_DIR=build-make-debug CXXFLAGS="-std=c++17 -O0 -g -Wall -Wextra -Wpedantic" all

$(APP): $(CORE_OBJ) $(APP_OBJ) $(FILESYSTEM_LIBS_FILE)
	@mkdir -p $(dir $@)
	$(CXX) $(CORE_OBJ) $(APP_OBJ) $(LDFLAGS) $(LDLIBS) $$(cat $(FILESYSTEM_LIBS_FILE)) -o $@

$(TESTS): $(CORE_OBJ) $(TEST_OBJ) $(FILESYSTEM_LIBS_FILE)
	@mkdir -p $(dir $@)
	$(CXX) $(CORE_OBJ) $(TEST_OBJ) $(LDFLAGS) $(LDLIBS) $$(cat $(FILESYSTEM_LIBS_FILE)) -o $@

$(PERFORMANCE_TESTS): $(CORE_OBJ) $(PERFORMANCE_OBJ) $(FILESYSTEM_LIBS_FILE)
	@mkdir -p $(dir $@)
	$(CXX) $(CORE_OBJ) $(PERFORMANCE_OBJ) $(LDFLAGS) $(LDLIBS) $$(cat $(FILESYSTEM_LIBS_FILE)) -o $@

$(FILESYSTEM_LIBS_FILE): Makefile
	@mkdir -p $(dir $@)
	@printf '#include <filesystem>\nint main(){std::filesystem::path p{"."}; return p.empty();}\n' > $(BUILD_DIR)/filesystem_check.cpp
	@if $(CXX) $(CXXFLAGS) $(BUILD_DIR)/filesystem_check.cpp $(LDFLAGS) $(LDLIBS) -o $(BUILD_DIR)/filesystem_check >/dev/null 2>&1; then \
		printf '%s\n' "" > $@; \
	elif $(CXX) $(CXXFLAGS) $(BUILD_DIR)/filesystem_check.cpp $(LDFLAGS) $(LDLIBS) -lstdc++fs -o $(BUILD_DIR)/filesystem_check >/dev/null 2>&1; then \
		printf '%s\n' "-lstdc++fs" > $@; \
	else \
		printf '%s\n' "Could not link a C++17 std::filesystem test program." >&2; \
		printf '%s\n' "Install a newer g++ or provide extra libraries via LDLIBS=..." >&2; \
		exit 1; \
	fi

$(BUILD_DIR)/obj/%.o: %.cpp Makefile
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

run: $(APP)
	$(APP) $(ARGS)

test: $(TESTS) $(APP)
	$(TESTS)
	@if command -v bash >/dev/null 2>&1; then \
		bash tests/test_cli.sh "$(APP)"; \
	else \
		echo "Skipping CLI shell test: bash was not found."; \
	fi

performance: $(PERFORMANCE_TESTS)
	MANDELBROT_PERFORMANCE_BINARY="$(abspath $(PERFORMANCE_TESTS))" ./scripts/run_performance_tests.sh

benchmark: $(APP)
	MANDELBROT_BINARY="$(abspath $(APP))" ./scripts/run_benchmarks.sh $(OUTPUT)

plots:
	./scripts/plot_results.py $(CSV)

image: $(APP)
	@mkdir -p results/images
	$(APP) --mode dynamic --threads 8 --granularity 16 --write-image results/images/example.ppm

clean:
	rm -rf build-make build-make-debug

help:
	@printf '%s\n' \
		"Targets:" \
		"  make                 Build release executable in build-make/bin/" \
		"  make debug           Build debug executable in build-make-debug/bin/" \
		"  make run ARGS='...'  Run the executable with optional arguments" \
		"  make test            Run C++ tests and CLI shell test when bash exists" \
		"  make performance     Run the short Release performance suite" \
		"  make benchmark       Run the full benchmark matrix" \
		"  make plots CSV=...   Generate summaries and SVG plots" \
		"  make image           Generate an example PPM image" \
		"  make clean           Remove Makefile build directories"

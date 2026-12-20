CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
INCLUDES := -Iinclude

LIB_SRC  := src/asset.cpp src/registry.cpp
BUILD    := build

.PHONY: all test clean

all: $(BUILD)/tracker

$(BUILD)/tracker: src/main.cpp $(LIB_SRC) include/asset.hpp include/registry.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) src/main.cpp $(LIB_SRC) -o $@

$(BUILD)/test_registry: tests/test_registry.cpp $(LIB_SRC) include/asset.hpp include/registry.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) tests/test_registry.cpp $(LIB_SRC) -o $@

test: $(BUILD)/test_registry
	cd $(BUILD) && ./test_registry

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

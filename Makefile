CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17 -O2 -MMD -MP -Iinclude

TARGET = lexer

SRC_DIR := src
BUILD_DIR := build
TEST_DIR := tests
TEST_BUILD_DIR := $(BUILD_DIR)/tests

SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))
DEPS = $(OBJS:.o=.d)

# All library object files excluding main.o (for linking tests)
LIB_OBJS = $(filter-out $(BUILD_DIR)/main.o, $(OBJS))

# Test sources and binaries
TEST_SRCS = $(wildcard $(TEST_DIR)/*_test.cpp)
TEST_BINS = $(patsubst $(TEST_DIR)/%_test.cpp, $(TEST_BUILD_DIR)/%_test, $(TEST_SRCS))
TEST_DEPS = $(TEST_BINS:=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Build a test executable linking all library objects
$(TEST_BUILD_DIR)/%_test: $(TEST_DIR)/%_test.cpp $(LIB_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $< $(LIB_OBJS)

# Run all tests
test: $(TEST_BINS)
	@for t in $(TEST_BINS); do \
		echo "========================================"; \
		echo "Running $$t"; \
		echo "========================================"; \
		$$t || exit 1; \
		echo ""; \
	done

# Run a specific test: e.g. make test-canonical_collection or make test-canonical_collection_test
test-%_test: $(TEST_BUILD_DIR)/%_test
	@echo "Running $<..."
	@./$<

test-%: $(TEST_BUILD_DIR)/%_test
	@echo "Running $<..."
	@./$<

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(DEPS) $(TEST_DEPS)

.PRECIOUS: $(TEST_BUILD_DIR)/%_test
.PHONY: all clean test
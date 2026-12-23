CXX = g++
CXXFLAGS = -std=c++17 -Iinclude -g -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-parameter -O3 -march=native

TARGET = chess
BUILD_DIR = build

SRCS = $(wildcard src/*.cpp)

OBJS = $(SRCS:%.cpp=$(BUILD_DIR)/%.o)
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: %.cpp
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(DEPS)

run: $(TARGET)
	.\$(TARGET)

clean:
	@if exist $(BUILD_DIR) rmdir /S /Q $(BUILD_DIR)
	@if exist $(TARGET) del /Q $(TARGET)

.PHONY: all clean

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -MMD -MP -I. -isystem external $(shell pkg-config --cflags raylib)
LDLIBS   = $(shell pkg-config --libs raylib)

BUILD = build/make

TARGET   = $(BUILD)/game

MODULE_DIRS = drone light logic map ml
LIB_SRCS    = $(foreach d,$(MODULE_DIRS),$(wildcard $(d)/*.cpp))
LIB_OBJS    = $(LIB_SRCS:%.cpp=$(BUILD)/%.o)
MAIN_OBJ    = $(BUILD)/main.o

EXAMPLE_SRCS = $(wildcard examples/*.cpp)
EXAMPLES     = $(EXAMPLE_SRCS:examples/%.cpp=$(BUILD)/examples/%)

all: $(TARGET)

$(TARGET): $(MAIN_OBJ) $(LIB_OBJS)
	$(CXX) $^ -o $@ $(LDLIBS)

examples: $(EXAMPLES)

$(BUILD)/examples/%: $(BUILD)/examples/%.o $(LIB_OBJS)
	$(CXX) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

run-%: $(BUILD)/examples/%
	./$<

clean:
	rm -rf $(BUILD)

.SECONDARY:

-include $(shell find $(BUILD) -name '*.d' 2>/dev/null)

.PHONY: all examples run clean

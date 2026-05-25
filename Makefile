# 基础配置
CXX := g++
CXXCOMMAND := -std=c++14 

#目录定义
BUILD = build

SRCS := $(wildcard ./*.cpp)
OBJS := $(patsubst ./%.cpp, $(BUILD)/%.o, $(SRCS))

all:$(OBJS)

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: ./%.cpp | $(BUILD)
	$(CXX) $(CXXCOMMAND) -c $< -o $@
 
clean:
	rm -rf $(BUILD)

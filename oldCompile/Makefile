# 基础配置
CXX := g++
CXXCOMMAND := -std=c++17 -Wall -g -O2
#CXXCOMMAND := -std=c++17
#CXXCOMMAND += -DOUTPUT_DEBUG
CXXCOMMAND += -DOUTPUT_INFO

#目录定义
BUILD = build
LIB = lib
LIBNAME = myMuduo
CPPFILEPATH = ./coreFile/

SRCS := $(wildcard $(CPPFILEPATH)*cpp)
OBJS := $(patsubst %.o, $(BUILD)/%.o, $(notdir $(SRCS:.cpp=.o)))
STATLIB := $(LIB)/statbil$(LIBNAME).a 

#all最终目的为实现这个目的
#会把所有的前置依赖实现
all:$(STATLIB) 

$(BUILD):
	mkdir -p $@

$(LIB):
	mkdir -p $@

$(BUILD)/%.o: $(CPPFILEPATH)%.cpp | $(BUILD)
	$(CXX) $(CXXCOMMAND) -c $< -o $@ -MMD -MP

$(STATLIB): $(OBJS) | $(LIB)
	ar rcs $@ $^

-include $(BUILD)/*.d
 
clean:
	rm -rf $(BUILD) $(LIB)  

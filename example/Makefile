SRC := /home/cmsmn/project/mymuduo/coreFile
LIB := /home/cmsmn/project/mymuduo/lib

CXX := g++
CXXFLAGS := -std=c++17
CXXFLAGS += -DOUTPUT_INFO
#CXXFLAGS += -DOUTPUT_DEBUG

LDFLAGS := -I$(SRC) -L$(LIB)
LDLIBS := -l:statbilmyMuduo.a -lpthread

# 取消所有内置隐式规则，强制走下面的自定义规则
MAKEFLAGS += -r

%: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)

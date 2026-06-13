SRC := /home/cmsmn/project/muduo_makefile
LIB := lib

CXX := g++
CXXCOMMAND := std=c++14
LDFLAGS := -I$(SRC) -L$(SRC)/$(LIB)
LDLIBS := -l:statbilmyMuduo.a -lpthread

%: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)


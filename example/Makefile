SRC := /home/cmsmn/project/mymuduo/coreFile
LIB := /home/cmsmn/project/mymuduo/lib

CXX := g++
CXXCOMMAND := std=c++14
LDFLAGS := -I$(SRC) -L$(LIB)
LDLIBS := -l:statbilmyMuduo.a -lpthread

%: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS) $(LDLIBS)


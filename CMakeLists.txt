cmake_minimum_required(VERSION 3.8)
project(NetworkLibrary)


#cpp 17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#编译期宏定义
add_definitions(-DOUTPUT_INFO)
#add_definitions(-OUTPUT_TRACE)
#add_definitions(-DOUTPUT_DEBUG)


# 配置编译选项
set(CMAKE_CXX_FLAGS ${CMAKE_CXX_FLAGS} -g)

# 加载子目录
add_subdirectory(src)
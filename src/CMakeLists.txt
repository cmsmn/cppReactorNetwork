#获取当前CMakeLists所在目录
set(SRC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

set(LIB_SOURCES 
 ${SRC_ROOT}/base/log.cpp
 
 ${SRC_ROOT}/http/httpContext.cpp
 ${SRC_ROOT}/http/httpResponse.cpp
 ${SRC_ROOT}/http/httpServer.cpp 

 ${SRC_ROOT}/poller/defaultPoller.cpp
 ${SRC_ROOT}/poller/epollPoller.cpp
 ${SRC_ROOT}/poller/poller.cpp 
 ${SRC_ROOT}/acceptor.cpp
 ${SRC_ROOT}/buffer.cpp
 ${SRC_ROOT}/channel.cpp
 ${SRC_ROOT}/currentThread.cpp
 ${SRC_ROOT}/eventLoop.cpp
 ${SRC_ROOT}/eventLoopThread.cpp
 ${SRC_ROOT}/eventLoopThreadPool.cpp
 ${SRC_ROOT}/inetAddress.cpp
 ${SRC_ROOT}/socket.cpp
 ${SRC_ROOT}/sockets.cpp
 ${SRC_ROOT}/tcpConnection.cpp
 ${SRC_ROOT}/tcpServer.cpp
 ${SRC_ROOT}/thread.cpp
 ${SRC_ROOT}/timer.cpp
 ${SRC_ROOT}/timerQueue_cpp11.cpp
 ${SRC_ROOT}/timestamp.cpp
)

message("======== LIB_SOURCES ========")
message("${LIB_SOURCES}")

# 静态库
add_library(staticNetLib STATIC ${LIB_SOURCES})
# 动态库
add_library(sharedNetLib SHARED ${LIB_SOURCES})

target_include_directories(staticNetLib
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)
target_include_directories(sharedNetLib
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

set_target_properties(staticNetLib PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib
)
set_target_properties(sharedNetLib PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
)
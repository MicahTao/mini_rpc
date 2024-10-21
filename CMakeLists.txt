cmake_minimum_required(VERSION 3.2)

project(rpc)

# 添加include目录
include_directories(
    ${PROJECT_SOURCE_DIR}
    /usr/include
    /usr/include/google/protobuf)

# link_directories(
#     /usr/lib
#     ${PROJECT_SOURCE_DIR}/lib)

file(GLOB_RECURSE SRC ${PROJECT_SOURCE_DIR}/rocket/*.cpp)
# aux_source_directory(${PROJECT_SOURCE_DIR}/rocket SRC) 只能搜索一层目录，不能搜索子目录

add_library(librpc STATIC ${SRC})
set_target_properties(librpc PROPERTIES OUTPUT_NAME "rocket")

set (LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

set (EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

set (TEST_SRC ${PROJECT_SOURCE_DIR}/testcases)

find_library(TINY_LIB tinyxml PATHS /usr/lib)
find_library(PROTO_LIB protobuf PATHS /usr/lib)

add_executable(test_tcp ${TEST_SRC}/test_tcp.cpp)
target_link_libraries(test_tcp librpc ${TINY_LIB} ${PROTO_LIB} )

add_executable(test_client ${TEST_SRC}/test_client.cpp)
target_link_libraries(test_client librpc ${TINY_LIB} ${PROTO_LIB} )







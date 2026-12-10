cmake_minimum_required(VERSION 3.22)
project(rpc_probe LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(_DEFAULT_SDK_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(GALILEO_SDK_ROOT "${_DEFAULT_SDK_ROOT}" CACHE PATH "Path to galileo-motion-sdk root")
add_executable(rpc_probe rpc_probe.cpp)
target_include_directories(rpc_probe PRIVATE
    ${GALILEO_SDK_ROOT}/include
    ${GALILEO_SDK_ROOT}/thirdparty/include)
target_link_directories(rpc_probe PRIVATE
    ${GALILEO_SDK_ROOT}/lib/android/arm64-v8a)
target_link_libraries(rpc_probe PRIVATE galileo_sdk HermesMM)

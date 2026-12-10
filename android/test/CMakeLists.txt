cmake_minimum_required(VERSION 3.22)
project(rpc_probe LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(GALILEO_SDK_ROOT "/home/galileo/Desktop/developEnv/galileo_robot_sdk")
add_executable(rpc_probe rpc_probe.cpp)
target_include_directories(rpc_probe PRIVATE
    ${GALILEO_SDK_ROOT}/include
    ${GALILEO_SDK_ROOT}/thirdparty/include)
target_link_directories(rpc_probe PRIVATE
    ${GALILEO_SDK_ROOT}/lib/android/arm64-v8a)
target_link_libraries(rpc_probe PRIVATE galileo_sdk HermesMM)

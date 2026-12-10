# galileo_jni: galileo robot SDK 的 Android JNI 桥
# 需通过 NDK 工具链构建（见 script/build/build_android.sh）：
#   cmake -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
#         -DANDROID_ABI=<abi> -DGALILEO_SDK_ROOT=<仓库根> ...
#
# 预编译库目录自适应两种仓库布局：
#   - galileo_robot_sdk（对外仓）: lib/android/<ABI>/
#   - ReDev_GRQ_SDK（源码仓）:     build/android-out/<ABI>/（本仓构建产物）
cmake_minimum_required(VERSION 3.22)
project(galileo_jni LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT GALILEO_SDK_ROOT)
    message(FATAL_ERROR "GALILEO_SDK_ROOT 未指定（仓库根目录）")
endif()
if(NOT ANDROID)
    message(FATAL_ERROR "本工程仅支持 Android NDK 工具链构建")
endif()

add_library(galileo_jni SHARED galileo_jni.cpp)

target_include_directories(galileo_jni PRIVATE
    ${GALILEO_SDK_ROOT}/include
    ${GALILEO_SDK_ROOT}/thirdparty/include
)

# 定位安卓预编译库（libgalileo_sdk.so + libHermesMM.so）
set(_CAND_LIB_DIR "")
foreach(_dir
        "${GALILEO_SDK_ROOT}/lib/android/${ANDROID_ABI}"
        "${GALILEO_SDK_ROOT}/build/android-out/${ANDROID_ABI}")
    if(EXISTS "${_dir}/libgalileo_sdk.so")
        set(_CAND_LIB_DIR "${_dir}")
        break()
    endif()
endforeach()
if(NOT _CAND_LIB_DIR)
    message(FATAL_ERROR "未找到安卓预编译库 libgalileo_sdk.so（lib/android/${ANDROID_ABI} 或 build/android-out/${ANDROID_ABI}）")
endif()
message(STATUS "galileo_jni link libs from: ${_CAND_LIB_DIR}")

# JNI 层直接使用 HermesMMCore/CServiceClient，两个库都要链
target_link_directories(galileo_jni PRIVATE ${_CAND_LIB_DIR})
target_link_libraries(galileo_jni PRIVATE galileo_sdk HermesMM log)

# Android 15+ / Google Play 合规：16KB page size 对齐
target_link_options(galileo_jni PRIVATE "-Wl,-z,max-page-size=16384")

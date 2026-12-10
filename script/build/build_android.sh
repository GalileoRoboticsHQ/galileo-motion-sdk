#!/usr/bin/env bash
# =============================================================================
# galileo_robot_sdk Android 构建：JNI 桥 + AAR + Demo App
#
# 流程: 1. NDK 交叉编译 android/jni → libgalileo_jni.so（双 ABI）
#       2. 将 libgalileo_jni.so 与 lib/android/<ABI>/ 下的 libgalileo_sdk.so、
#          libHermesMM.so 拷入 AAR 模块 jniLibs
#       3. Gradle 构建 galileo-robot-sdk.aar 与 demo-app.apk（--native-only 跳过）
#
# 前置: NDK r27+（ANDROID_NDK 可覆盖）、Gradle 7.6.x（GRADLE_BIN 可覆盖，需
#       JDK 11）、Android SDK（platforms;android-33 + build-tools，ANDROID_HOME
#       可覆盖）；lib/android/<ABI>/ 预编译库已就位
#
# 用法: ./script/build/build_android.sh [arm64-v8a|x86_64|all] [--native-only]
# =============================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SOURCE_DIR="$(cd "$SCRIPT_DIR/../.." && pwd)"

fail() { echo "[build_android] 错误: $*" >&2; exit 1; }

ABI_LIST=()
NATIVE_ONLY=0
for a in "$@"; do
  case "$a" in
    arm64-v8a|x86_64) ABI_LIST+=("$a") ;;
    --native-only) NATIVE_ONLY=1 ;;
    *) fail "未知参数: $a" ;;
  esac
done
[ ${#ABI_LIST[@]} -gt 0 ] || ABI_LIST=(arm64-v8a)

NDK=${ANDROID_NDK:-$HOME/Android/Sdk/ndk/android-ndk-r27c}
GRADLE_BIN=${GRADLE_BIN:-$HOME/Android/gradle-7.6.4/bin/gradle}
JNILIBS="$SOURCE_DIR/android/galileo-robot-sdk/src/main/jniLibs"

[ -f "$NDK/source.properties" ] || fail "未找到 NDK: $NDK（安装或设置 ANDROID_NDK）"

build_one_abi() {
  local ABI=$1
  [ -f "$SOURCE_DIR/lib/android/$ABI/libgalileo_sdk.so" ] || \
    fail "缺少 lib/android/$ABI/libgalileo_sdk.so（由 ReDev_GRQ_SDK 仓产出后拷入）"

  local BUILD_DIR="$SOURCE_DIR/android/jni/build/$ABI"
  echo "==> 编译 JNI 桥 (ANDROID_ABI=$ABI)"
  cmake -S "$SOURCE_DIR/android/jni" -B "$BUILD_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="$ABI" \
    -DANDROID_PLATFORM=android-26 \
    -DCMAKE_BUILD_TYPE=Release \
    -DGALILEO_SDK_ROOT="$SOURCE_DIR"
  cmake --build "$BUILD_DIR" -j"$(nproc)"

  echo "==> 拷贝 jniLibs ($ABI)"
  mkdir -p "$JNILIBS/$ABI"
  cp -f "$BUILD_DIR/libgalileo_jni.so" "$JNILIBS/$ABI/"
  cp -f "$SOURCE_DIR/lib/android/$ABI/libgalileo_sdk.so" \
        "$SOURCE_DIR/lib/android/$ABI/libHermesMM.so" "$JNILIBS/$ABI/"
  ls -lh "$JNILIBS/$ABI/"
}

for abi in "${ABI_LIST[@]}"; do build_one_abi "$abi"; done

if [ "$NATIVE_ONLY" = "1" ]; then
  echo "==> 完成（--native-only，未执行 Gradle 构建）"
  exit 0
fi

[ -x "$GRADLE_BIN" ] || fail "未找到 Gradle: $GRADLE_BIN（安装或设置 GRADLE_BIN）"
echo "==> Gradle 构建 AAR + Demo APK"
cd "$SOURCE_DIR/android"
"$GRADLE_BIN" --no-daemon :galileo-robot-sdk:assembleRelease :demo-app:assembleDebug

echo "==> 完成:"
ls -lh "$SOURCE_DIR/android/galileo-robot-sdk/build/outputs/aar/" 2>/dev/null
ls -lh "$SOURCE_DIR/android/demo-app/build/outputs/apk/debug/" 2>/dev/null

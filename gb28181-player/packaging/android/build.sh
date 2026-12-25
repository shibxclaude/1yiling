#!/usr/bin/env bash
# 构建安卓 arm64 安装包，产物放到 dist/。需要约 10 GB 磁盘。
# 环境变量：
#   QT_ANDROID        Qt 5.15 的 android 目录，如 ~/Qt/5.15.2/android
#   ANDROID_SDK_ROOT  已安装 platforms;android-33、build-tools;30.0.3（Qt 5.15 的打包工具不支持 31 以上）
#   ANDROID_NDK_ROOT  NDK r21e（Qt 5.15 对应的版本）
#   OPENSSL_ANDROID   OpenSSL 1.1.1 的 arm64-v8a 目录，内含 libssl_1_1.so、libcrypto_1_1.so（可用 github.com/KDAB/android_openssl）
#   KEYSTORE KEY_ALIAS KEYSTORE_PASS  签名密钥，不要放进仓库；三个都不设时生成调试包
set -euo pipefail
: "${QT_ANDROID:?}" "${ANDROID_SDK_ROOT:?}" "${ANDROID_NDK_ROOT:?}" "${OPENSSL_ANDROID:?}"
src=$(cd "$(dirname "$0")/../.." && pwd)
build=${BUILD_DIR:-$src/build-android}; abi=arm64-v8a
mkdir -p "$build" "$src/dist"
tc=$ANDROID_NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64/bin
if [[ ! -e $build/ffmpeg/lib/libavcodec.so ]]; then
  bash "$src/packaging/ffmpeg.sh" "$build/ffmpeg" --target-os=android --arch=aarch64 --enable-cross-compile \
    --cc="$tc/aarch64-linux-android24-clang" --cxx="$tc/aarch64-linux-android24-clang++" --nm="$tc/llvm-nm" \
    --ar="$tc/llvm-ar" --ranlib="$tc/llvm-ranlib" --strip="$tc/llvm-strip"
fi
res=$build/package; rm -rf "$res"; mkdir -p "$res/res/drawable"
cp "$src/packaging/android/AndroidManifest.xml" "$res/"; cp "$src/packaging/android/icon.png" "$res/res/drawable/"
libs=$(ls "$build"/ffmpeg/lib/*.so | paste -sd';'); libs="$libs;$OPENSSL_ANDROID/libssl_1_1.so;$OPENSSL_ANDROID/libcrypto_1_1.so"
cmake -S "$src" -B "$build/obj" -DCMAKE_BUILD_TYPE=Release -DGBPLAYER_TESTS=OFF \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" -DANDROID_ABI=$abi -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_shared \
  -DANDROID_SDK="$ANDROID_SDK_ROOT" -DANDROID_SDK_BUILD_TOOLS_REVISION=30.0.3 -DCMAKE_FIND_ROOT_PATH="$QT_ANDROID" -DCMAKE_PREFIX_PATH="$QT_ANDROID" -DFFMPEG_ROOT="$build/ffmpeg" \
  -DANDROID_PACKAGE_SOURCE_DIR="$res" -DANDROID_EXTRA_LIBS="$libs"
cmake --build "$build/obj" -j"$(nproc)"
grep -i "buildtools" "$build/obj/android_deployment_settings.json" || true
sign=()
[[ -n ${KEYSTORE:-} ]] && sign=(--release --sign "$KEYSTORE" "${KEY_ALIAS:?}" --storepass "${KEYSTORE_PASS:?}")
"$QT_ANDROID/bin/androiddeployqt" --input "$build/obj/android_deployment_settings.json" --output "$build/obj/android-build" --android-platform android-33 --gradle "${sign[@]}"
version=$(sed -nE 's/^project\(gbplayer VERSION ([0-9.]+).*/\1/p' "$src/CMakeLists.txt")
cp "$(find "$build/obj/android-build/build/outputs/apk" -name '*.apk' -printf '%T@ %p\n' | sort -n | tail -1 | cut -d' ' -f2-)" "$src/dist/gbplayer-$version-$abi.apk"

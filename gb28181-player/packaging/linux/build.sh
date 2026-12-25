#!/usr/bin/env bash
# 在目标系统（或同源容器）里构建安装包，产物放到 dist/。
# 用法：build.sh deb|rpm
# 需要：gcc、cmake、nasm、curl、xz，以及 Qt 5.12 以上的开发包（quick、quickcontrols2、multimedia、websockets）
set -euo pipefail
kind=${1:?用法：build.sh deb|rpm}
src=$(cd "$(dirname "$0")/../.." && pwd)
version=$(sed -nE 's/^project\(gbplayer VERSION ([0-9.]+).*/\1/p' "$src/CMakeLists.txt")
build=${BUILD_DIR:-/tmp/gbplayer-build}; root=$build/root
mkdir -p "$build" "$src/dist"
[[ -e $build/ffmpeg/lib/libavcodec.so ]] || bash "$src/packaging/ffmpeg.sh" "$build/ffmpeg"

cmake -S "$src" -B "$build/obj" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DGBPLAYER_TESTS="${TESTS:-OFF}" \
  -DFFMPEG_ROOT="$build/ffmpeg" -DCMAKE_INSTALL_RPATH='$ORIGIN/../lib/gbplayer' -DCMAKE_BUILD_RPATH="$build/ffmpeg/lib"
cmake --build "$build/obj" -j"$(nproc)"
rm -rf "$root"; DESTDIR=$root cmake --install "$build/obj" --strip
mkdir -p "$root/usr/lib/gbplayer"
cp -a "$build"/ffmpeg/lib/lib*.so.* "$root/usr/lib/gbplayer/"

if [[ $kind == deb ]]; then
  arch=$(dpkg --print-architecture)
  mkdir -p "$root/DEBIAN"
  # 依赖由程序实际链接的库算出；QML 模块是运行时加载的，需要手工列出
  mkdir -p "$build/deb/debian"; : > "$build/deb/debian/control"
  libs=$(cd "$build/deb" && dpkg-shlibdeps -O --ignore-missing-info -l"$root/usr/lib/gbplayer" -e"$root/usr/bin/gbplayer" 2>/dev/null | sed 's/^shlibs:Depends=//')
  cat > "$root/DEBIAN/control" <<CONTROL
Package: gbplayer
Version: $version
Architecture: $arch
Maintainer: gbplayer
Section: video
Depends: $libs, qml-module-qtquick2, qml-module-qtquick-window2, qml-module-qtquick-layouts, qml-module-qtquick-templates2, qml-module-qtquick-controls2, qml-module-qtquick-dialogs, qml-module-qtquick-controls, qml-module-qtquick-privatewidgets, qml-module-qt-labs-folderlistmodel, qml-module-qt-labs-settings, libqt5multimedia5-plugins
Recommends: fonts-noto-cjk | fonts-wqy-microhei | fonts-wqy-zenhei
Description: 视频播放器
 查看国标 GB28181 平台上的实时视频和录像，支持分屏、云台和轮巡。
CONTROL
  dpkg-deb --root-owner-group --build "$root" "$src/dist/gbplayer_${version}_$arch.deb"
else
  mkdir -p "$build/rpm"
  rpmbuild -bb --define "_topdir $build/rpm" --define "_rpmdir $src/dist" --define "gb_root $root" --define "gb_version $version" "$src/packaging/linux/gbplayer.spec"
fi

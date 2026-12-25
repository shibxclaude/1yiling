#!/usr/bin/env bash
# 编译播放器所需的最小 FFmpeg（LGPL，动态库）。用法：ffmpeg.sh 安装目录 [额外的 configure 参数…]
set -euo pipefail
prefix=$1; shift
version=7.1.1
sha=733984395e0dbbe5c046abda2dc49a5544e7e0e1e2366bba849222ae9e3a03b1
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
cd "$work"
curl -fsSL --retry 3 -o ffmpeg.tar.xz "https://ffmpeg.org/releases/ffmpeg-$version.tar.xz"
echo "$sha  ffmpeg.tar.xz" | sha256sum -c -
tar xf ffmpeg.tar.xz; cd "ffmpeg-$version"
./configure --prefix="$prefix" --enable-shared --disable-static --disable-programs --disable-doc --disable-debug \
  --disable-autodetect --disable-everything --disable-network --disable-avdevice --disable-avfilter --disable-postproc \
  --enable-demuxer=flv --enable-decoder=h264,hevc,aac,pcm_alaw,pcm_mulaw --enable-parser=h264,hevc,aac "$@"
make -j"$(nproc)" >/dev/null
make install >/dev/null

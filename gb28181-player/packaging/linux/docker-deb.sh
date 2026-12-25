#!/usr/bin/env bash
# 在 Ubuntu 20.04 容器里构建 deb：它与银河麒麟桌面 V10（SP1）同源，生成的包也能在更新的系统上安装。
# 用法：docker-deb.sh [amd64|arm64]；构建其他架构需要 docker 支持该架构（同架构机器，或已配置 qemu）
set -euo pipefail
arch=${1:-$(dpkg --print-architecture)}
src=$(cd "$(dirname "$0")/../.." && pwd)
docker run --rm --platform "linux/$arch" -v "$src:/src" -e TESTS -e OWNER="$(id -u):$(id -g)" ubuntu:20.04 bash -c '
set -e
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends g++ cmake make nasm curl ca-certificates xz-utils dpkg-dev \
  qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev qtmultimedia5-dev libqt5websockets5-dev >/dev/null
bash /src/packaging/linux/build.sh deb
chown -R "$OWNER" /src/dist'

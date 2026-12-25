# 构建与打包

产物都放在 `dist/`。Qt 使用 5.12 以上的 5.x，FFmpeg 使用 6.1 以上（更早的版本不支持 FLV 里的 H.265，脚本会自行编译 7.1.1）。

## 本机开发

```bash
sudo apt install g++ cmake ninja-build qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev qtmultimedia5-dev libqt5websockets5-dev \
  libavformat-dev libavcodec-dev libswscale-dev libswresample-dev   # 要求 libavformat ≥ 60.16
cmake -S . -B build -G Ninja && cmake --build build && ctest --test-dir build --output-on-failure
```

没有真实平台时，用 `tools/fake_platform.py --port 18443 --flv-dir tests/data` 启动假平台，用户名任意，密码 `test1234`。

## 麒麟、统信、Ubuntu（deb）

```bash
packaging/linux/docker-deb.sh          # 与本机同架构
packaging/linux/docker-deb.sh arm64    # 飞腾、鲲鹏等 arm64 机器
sudo apt install ./dist/gbplayer_1.0.0_amd64.deb
```

在 Ubuntu 20.04 容器里构建，它与银河麒麟桌面 V10（SP1）同源。龙芯（loongarch64）没有对应容器，须在目标机器上装好依赖后运行 `packaging/linux/build.sh deb`。

## 银河麒麟服务器版、openEuler（rpm）

在目标机器上安装 `gcc-c++ cmake nasm rpm-build qt5-qtbase-devel qt5-qtdeclarative-devel qt5-qtquickcontrols2-devel qt5-qtmultimedia-devel qt5-qtwebsockets-devel`，再运行 `packaging/linux/build.sh rpm`。

## Windows

在装有 Visual Studio、Qt 5.15、Inno Setup 6 的机器上运行 `packaging/windows/build.ps1`，参数说明见脚本开头。

## 安卓

`packaging/android/build.sh`，环境变量说明见脚本开头。正式发布须用自己的签名密钥；换了密钥，用户只能先卸载旧版再安装。密钥不要放进仓库。

## 用 GitHub 构建

仓库里的 `.github/workflows/player.yml` 可以构建 Linux（amd64、arm64）、Windows 和安卓安装包，只能手动触发。

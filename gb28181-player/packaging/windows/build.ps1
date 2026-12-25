# 构建 Windows 安装包，产物放到 dist\。
# 需要：Visual Studio 2019 或 2022（C++）、CMake、Qt 5.15 msvc2019_64（含 multimedia、websockets）、Inno Setup 6、
#       FFmpeg 7.1 的 win64-lgpl-shared 开发包（含 include、lib、bin）、OpenSSL 1.1.1 的两个 dll（Qt 5.15 只支持 1.1）
# 用法：build.ps1 -Qt C:\Qt\5.15.2\msvc2019_64 -FFmpeg C:\ffmpeg -OpenSsl C:\openssl-1.1\bin
param([Parameter(Mandatory)][string]$Qt, [Parameter(Mandatory)][string]$FFmpeg, [Parameter(Mandatory)][string]$OpenSsl)
$ErrorActionPreference = 'Stop'
function Run { & $args[0] $args[1..($args.Count - 1)]; if ($LASTEXITCODE) { throw "$($args[0]) 失败：$LASTEXITCODE" } }
$src = (Resolve-Path "$PSScriptRoot\..\..").Path
$version = [regex]::Match((Get-Content "$src\CMakeLists.txt" -Raw), 'project\(gbplayer VERSION ([0-9.]+)').Groups[1].Value
$build = "$src\build-win"; $stage = "$build\stage"
Run cmake -S $src -B $build -A x64 "-DCMAKE_PREFIX_PATH=$Qt" "-DFFMPEG_ROOT=$FFmpeg" -DGBPLAYER_TESTS=OFF
Run cmake --build $build --config Release
Remove-Item $stage -Recurse -Force -ErrorAction Ignore
New-Item $stage -ItemType Directory | Out-Null
Copy-Item "$build\Release\gbplayer.exe" $stage
foreach ($n in 'avformat', 'avcodec', 'avutil', 'swscale', 'swresample') { Copy-Item "$FFmpeg\bin\$n-*.dll" $stage }
Copy-Item "$OpenSsl\libssl-1_1-x64.dll", "$OpenSsl\libcrypto-1_1-x64.dll" $stage
Run "$Qt\bin\windeployqt.exe" --release --qmldir "$src\src\ui\qml" --no-compiler-runtime "$stage\gbplayer.exe"
# VC 运行库直接放在程序目录，用户不需要另外安装
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
$crt = Get-ChildItem "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC14*.CRT" -Directory | Sort-Object FullName | Select-Object -Last 1
if (-not $crt) { throw '找不到 VC 运行库' }
Copy-Item "$($crt.FullName)\*.dll" $stage
Run "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" "/DAppVersion=$version" "/DStage=$stage" "$PSScriptRoot\installer.iss"

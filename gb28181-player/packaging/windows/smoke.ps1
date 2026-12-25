# 静默安装 dist 里的安装包，启动程序并截图，确认 10 秒后仍在运行，再卸载。结果放到 smoke\。
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path; $out = "$root\smoke"
New-Item $out -ItemType Directory -Force | Out-Null
$setup = (Get-ChildItem "$root\dist\*.exe")[0].FullName
$p = Start-Process $setup '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART' -Wait -PassThru
if ($p.ExitCode) { throw "安装失败：$($p.ExitCode)" }
$dir = "$env:ProgramFiles\GbPlayer"
# 去掉开发工具的路径，避免借用构建机上的 Qt 和运行库
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Get-ChildItem env:QT*, env:QML* | ForEach-Object { Remove-Item "env:$($_.Name)" }
$app = Start-Process "$dir\gbplayer.exe" '--data', "$out\data" -PassThru
Start-Sleep 10
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
$bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
[System.Drawing.Graphics]::FromImage($bmp).CopyFromScreen(0, 0, 0, 0, $bmp.Size)
$bmp.Save("$out\screen.png")
$app.Refresh()
Get-ChildItem "$out\data" -Recurse -Filter *.log | ForEach-Object { Get-Content $_.FullName -Encoding UTF8 }
if ($app.HasExited) { throw "程序已退出：$($app.ExitCode)" }
"窗口标题：$($app.MainWindowTitle)"
if (-not $app.MainWindowHandle) { throw '没有出现窗口' }
$own = $app.Modules | Where-Object { $_.ModuleName -match 'ssl|crypto|avcodec|vcruntime|msvcp|Qt5Core' }
$own | ForEach-Object { $_.FileName }
Stop-Process $app -Force; Start-Sleep 2
$u = Start-Process "$dir\unins000.exe" '/VERYSILENT', '/SUPPRESSMSGBOXES' -Wait -PassThru
"卸载：$($u.ExitCode)"

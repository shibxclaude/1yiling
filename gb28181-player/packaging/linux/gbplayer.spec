Name:     gbplayer
Version:  %{gb_version}
Release:  1
Summary:  视频播放器
License:  Proprietary
# 自带的 FFmpeg 只供本程序使用，不作为系统库提供，也不向外要求
%global __provides_exclude_from ^/usr/lib/gbplayer/.*$
%global __requires_exclude ^lib(av|sw)[a-z]+\\.so.*$
Requires: qt5-qtquickcontrols, qt5-qtquickcontrols2, qt5-qtmultimedia

%description
查看国标 GB28181 平台上的实时视频和录像，支持分屏、云台和轮巡。

%install
cp -a %{gb_root}/. %{buildroot}/

%files
/usr/bin/gbplayer
/usr/lib/gbplayer
/usr/share/applications/gbplayer.desktop
/usr/share/icons/hicolor/scalable/apps/gbplayer.svg

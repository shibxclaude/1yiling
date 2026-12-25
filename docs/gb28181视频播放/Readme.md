# AI 代码生成提示词：基于 GB28181 的跨平台视频播放软件套件

> 使用方法：将本文件全部内容复制给 AI 编程助手（Claude Code / Cursor / 其他），按需分阶段执行。
> 建议先让 AI 输出架构设计与项目骨架，确认后再逐阶段生成代码。

---

## 一、项目背景与总体目标

我已有一套基于 GB28181（GB/T 28181-2016/2022）的视频管理平台，运行环境包含：
- 媒体服务器：ZLMediaKit
- 流处理工具：FFmpeg 9.1
- 数据库：MySQL 8.4
- 操作系统：Linux 服务器

现需要重新开发一整套**多端视频播放软件**，统一由服务端提供 GB28181 信令能力与媒体分发能力，各端只负责设备管理、清单拉取与视频播放：

| 端 | 操作系统/形态 | 技术栈要求 | 播放方式 |
|---|---|---|---|
| 桌面客户端 | Windows 10 | C++17 + Qt | 直接播放国标设备视频流 |
| 国产客户端 A | 麒麟 V10 / V11（Kylin OS，Linux） | C++17 + Qt（与 Windows 同源码） | 同上 |
| 国产客户端 B | 统信 UOS（Linux） | C++17 + Qt（与 Windows 同源码） | 同上 |
| Web 端 | Chrome / Edge / 国产浏览器 | Vue 3 + TypeScript | 播放国标设备视频（由服务端转协议，非原生 RTSP） |
| Android 端 | Android 8.0+ | Kotlin | 直接播放 RTSP 流 |

所有端都必须能：**基于 GB28181 信令拉取设备清单（Catalog）→ 获取全部设备与通道 → 发起点播并播放视频流 → 停止播放**。

---

## 二、总体架构（必须遵守）

```
┌─────────────┐  ┌──────────────┐  ┌─────────────┐  ┌──────────┐  ┌──────────┐
│ C++ 桌面客户端│  │ 国产客户端     │  │ Web 前端     │  │ Android  │  │ 国标设备   │
│ Win/麒麟/UOS │  │ (Qt 同源码)   │  │ Vue3        │  │ Kotlin   │  │ IPC/NVR   │
└──────┬──────┘  └──────┬───────┘  └──────┬──────┘  └────┬─────┘  └────┬─────┘
       │ REST(鉴权JWT)   │ REST            │ REST         │ REST        │ SIP/GB28181
       └────────┬───────┴────────┬────────┴──────┬───────┘             │
                ▼                ▼               ▼                     ▼
   ┌──────────────────────────────────────────────┐        ┌────────────────┐
   │           统一服务端 (信令服务)                 │◄─SIP──┤  GB28181 设备   │
   │  - SIP 信令服务（REGISTER/Catalog/INVITE/      │        │  摄像头/NVR     │
   │    BYE/Keepalive，UDP+TCP，支持级联可选）        │        └───────┬────────┘
   │  - 设备/通道管理，目录订阅与刷新                  │                │ RTP PS 流
   │  - REST API + JWT 鉴权                         │                ▼
   │  - MySQL 8.4 存储                              │        ┌────────────────┐
   │  - 对接 ZLMediaKit REST API：                   │───────►│   ZLMediaKit    │
   │    addStreamProxy/openRtpServer/在线流查询       │        │ 收流→转协议分发  │
   └──────────────────────────────────────────────┘        └───────┬────────┘
                                                                   │
                        Web: WebRTC / HTTP-FLV / HLS  ◄────────────┤
                        桌面端: RTSP (rtsp://zlm/...)  ◄────────────┤
                        Android: RTSP 直连             ◄────────────┘
```

关键架构决策（不得偏离）：
1. **所有端不直接实现 GB28181 SIP 协议栈**，统一调用服务端 REST API 完成设备目录查询、点播、停止；服务端负责与设备的 SIP 交互和与 ZLMediaKit 的媒体对接。这能大幅降低多端复杂度。
2. **浏览器不直接播 RTSP**：由 ZLMediaKit 将国标 RTP/PS 流转换为 WebRTC（首选，低延迟）、HTTP-FLV（次选）、HLS（兼容兜底），Web 端按优先级自动降级选择。
3. **桌面客户端（Windows/麒麟/UOS）共用一套 C++ Qt 源码**，通过条件编译与 CMake 平台判断适配三平台，禁止为每个平台另起仓库。
4. **Android 端直接使用 RTSP 地址播放**（服务端点播成功后返回 `rtsp://` 地址），不实现 SIP。
5. 保留现有 ZLMediaKit、MySQL 资产复用，服务端通过 ZLMediaKit 的 REST Hook/API 完成收流与拉流代理。

---

## 三、服务端设计要求

### 3.1 技术选型
- 语言/框架：Java 17 + Spring Boot 3.x（与现有平台生态一致）；HTTP 服务 + Netty 实现 SIP 信令（或集成成熟 SIP 库如 jain-sip / dynq SIP 栈）
- 数据库：MySQL 8.4，提供完整建表 SQL
- 媒体对接：ZLMediaKit REST API（`openRtpServer`、`addStreamProxy`、`getMediaList`、`close_streams`）+ REST Hook 回调（`on_stream_changed`、`on_media_publish`、`on_stream_none_reader` 自动收流释放）

### 3.2 GB28181 信令功能（必须实现）
- 设备注册：接收设备 REGISTER（含 Digest 认证 401 挑战）、注册有效期管理与刷新
- 心跳：KEEPALIVE 接收与超时离线判定（可配置超时倍数）
- 设备目录：向设备发 Catalog 查询，解析 DEVICE LIST 报文（支持 SNAT 分包合并），落库设备与通道
- 通道状态刷新：定期/订阅方式刷新通道 OnOff 状态
- 实时点播：INVITE（SDP 携带 s=Play、SSRC、媒体服务器收流端口）→ ACK → 收流；返回给客户端统一的流地址（RTSP/FLV/HLS/WebRTC 播放地址 + TCP/UDP 收流模式可选）
- 停止点播：BYE 并释放 ZLMediaKit 收流端口
- 录像查询与回放：DeviceID 查询录像（RecordInfo）、INVITE s=Playback、倍速控制（Scale）、拖动（可选，作为二期）
- 云台控制：PTZ 指令下发（A50F 组合指令）
- 语音对讲（可选二期）
- 兼容性开关：平台编码 2016/2022、TCP/UDP 收流、多 SMP 报文合并

### 3.3 REST API（给各端调用，必须提供 OpenAPI 文档）
```
POST /api/auth/login            登录，返回 JWT
GET  /api/devices               设备列表（分页、关键字、在线状态过滤）
GET  /api/devices/{deviceId}/channels   通道列表（分页、过滤、状态）
POST /api/play/start            点播 {deviceId, channelId, tcpMode?} → 返回 {rtsp, flv, hls, webrtc, ssrc, streamId}
POST /api/play/stop             停止 {streamId}
POST /api/play/broadcast        语音广播（可选）
GET  /api/record/query          录像查询 {deviceId, channelId, startTime, endTime}
POST /api/record/play           录像回放 → 返回流地址
POST /api/ptz/control           云台 {channelId, direction, speed}
GET  /api/streams/online        当前在线流列表
```
统一响应结构 `{code, message, data}`；错误码规范；全链路 JWT 鉴权；接口幂等（重复点播返回已有流）。

### 3.4 数据库表（至少包含）
`user`（用户与角色）、`gb_device`（国标设备：device_id、IP、端口、注册时间、心跳时间、在线状态）、`gb_channel`（通道：device_id、channel_id、名称、厂商、OnOff、经纬度）、`gb_stream`（流：stream_id、channel_id、ssrc、收流端口、开始时间、播放地址）、`play_log`（操作审计）。

---

## 四、C++ 桌面客户端（Windows 10 + 麒麟 V10/V11 + 统信 UOS）

### 4.1 技术栈与构建
- C++17，Qt 5.15 LTS（麒麟/UOS 仓库普遍自带 Qt5，避免依赖 Qt6 造成国产平台适配困难）
- 播放内核：FFmpeg（libavcodec/libavformat，软解 + 可选硬解：Windows D3D11VA / 麒麟 VPU 可后续扩展）+ SDL2/OpenGL 渲染；不使用仅限 Windows 的播放库
- 构建：CMake（最低 3.16），单仓库多平台：
  - Windows：MSVC 2019/2022 x64，Qt 官方安装包，windeployqt 打包，Inno Setup / NSIS 生成安装程序（`setup_x64.exe`，可直接安装）
  - 麒麟 V10/V11、统信 UOS：支持 x86_64、arm64（飞腾/鲲鹏）、loongarch64 三架构，产出 `.deb`（UOS/麒麟 V10 桌面版）与 `.rpm`（麒麟服务器/银河麒麟高级版），提供 `arm64` 交叉编译说明
- 播放地址来源：登录服务端后点播，服务端返回 `rtsp://` 地址，客户端直接 RTSP over TCP 拉流播放（延迟优化：FFmpeg 参数 `rtsp_transport=tcp`、低延迟 probe）

### 4.2 功能需求
1. **登录页**：服务端地址、端口、账号密码，记住配置（QSettings），JWT 获取与过期自动重登
2. **设备管理页**：
   - 设备列表：名称、国标编号、厂商、在线状态、心跳时间；手动/定时刷新按钮触发服务端重新拉取 Catalog
   - 通道树：设备 → 通道两级树形结构，显示通道名称、编号、在线状态、是否在播
   - 搜索过滤框
3. **视频播放页**：
   - 单画面 / 4 分屏 / 9 分屏 / 16 分屏切换
   - 双击通道树即点播到当前选中画面；拖拽通道到画面窗口点播
   - 每个窗口独立控制：播放、停止、抓图（保存 PNG/JPG）、全屏
   - 多路并发播放（至少 9 路同屏 720P 流畅，解码线程分离，丢帧策略可配）
   - 播放信息叠加：通道名、码率、帧率、分辨率、延迟
4. **云台控制面板**：八方向 + 变倍/聚焦/光圈，速度 1-7 级
5. **录像回放（一期可选，二期必备）**：按日期查询录像条、时间轴拖动、倍速
6. **其他**：系统托盘、日志系统（按天滚动，级别可调）、设置页（播放参数、网络超时）、断线自动重连（服务端断连与流断连）

### 4.3 工程结构要求
```
client-desktop/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── core/          # 信号槽式网络层(QNetworkAccessManager封装)、JWT管理、配置
│   ├── api/           # 服务端 REST API 封装（与 server 的 OpenAPI 一一对应）
│   ├── player/        # FFmpeg 解码线程、SDL/OpenGL 渲染窗口、音视频同步
│   ├── ui/            # 登录、设备页、分屏播放布局、云台面板、设置 (.ui + 代码)
│   └── utils/         # 日志、字符串、跨平台路径
├── platform/          # 平台差异代码：windows/ kylin/ uos/（条件编译）
├── packaging/         # inno-setup.iss / deb 打包脚本 / rpm spec
└── docs/BUILD.md      # 三平台构建说明
```

---

## 五、Web 前端（Vue 3）

### 5.1 技术栈
- Vue 3 + TypeScript + Vite + Pinia + Element Plus
- 播放器：**首选 WebRTC**（WVP 标准信令方式：先向服务端 `/api/play/start` 拿到 WebRTC 播放信息，通过 ZLMediaKit 的 webrtc 信令 `index.html?play=...` / `/index/api/webrtc?...` 协商），**降级 HTTP-FLV**（mpegts.js/flv.js），**兜底 HLS**（hls.js）。封装统一播放器组件自动探测降级。

### 5.2 功能需求
1. 登录页（JWT）
2. 设备与通道管理页：设备列表、通道列表（树形）、状态刷新
3. 实时播放页：4/9/16 分屏布局、点播/停止、全屏、截图（canvas 截帧）、音量控制
4. 录像回放页（可选二期）
5. 兼容 Chrome/Edge 及国产浏览器（奇安信、360 安全浏览器内核一般同 Chromium，需验证）

---

## 六、Android 端（Kotlin）

### 6.1 技术栈
- Kotlin + AndroidX，minSdk 26，Retrofit + OkHttp + Coroutines + MVVM（或 MVI）
- 播放器：**ExoPlayer（Media3）RTSP 模块**为主；内置备选 ijkplayer（so 库含 arm64-v8a），封装 `PlayerManager` 可切换内核
- 服务端点播成功后返回 RTSP 地址直接播放

### 6.2 功能需求
1. 登录页（记住服务器地址与账号）
2. 设备/通道列表页（下拉刷新触发目录更新）
3. 播放页：单画面与 4 分屏（双击全屏）、播放/停止、截图（保存相册）、云台虚拟摇杆
4. 横竖屏自适应、网络状态监听与流断线重连

---

## 七、非功能性要求（各端通用）

1. **播放延迟目标**：桌面/WebRTC ≤ 1s；HTTP-FLV ≤ 3s；HLS ≤ 10s；Android RTSP ≤ 2s
2. **稳定性**：所有网络操作有超时与重试；流中断自动重连（指数退避，上限 5 次）；服务端信令与 ZLM 状态一致（BYE 失败也要释放资源）
3. **安全**：JWT 鉴权全覆盖；接口防重放（时间戳+随机数可选）；日志脱敏（不打密码、SSRC 可打）
4. **性能**：服务端单机支持 ≥ 200 路设备注册、≥ 50 路并发点播信令；桌面端 9 路 720P 同播 CPU 占用给出实测数据
5. **日志**：服务端 logback 滚动日志；客户端按天滚动；关键链路（注册、目录、INVITE、收流、播放）全部留痕
6. **文档**：README（总体架构图、部署手册）、OpenAPI 文档（swagger/knife4j）、三端构建打包文档、验收测试用例清单

---

## 八、交付物清单

```
gb28181-suite/
├── server/          # Spring Boot 3 服务端（含建表 SQL、application.yml、SIP 配置）
├── client-desktop/  # C++ Qt 客户端（Win + 麒麟 + UOS 同源码，CMake）
├── web/             # Vue3 Web 前端
├── android/         # Android Kotlin 客户端
├── deploy/          # docker-compose（server + zlm + mysql）与裸机部署脚本
└── docs/            # 架构设计、API 文档、构建部署手册、测试报告模板
```

---

## 九、开发顺序与验收标准（分阶段生成代码）

**阶段 1 服务端**：建表 SQL → SIP 信令服务（注册/心跳/目录/点播/停止）→ REST API → 对接 ZLMediaKit → 用真实摄像头（或 SIP 模拟器，如 writeton/wvp 模拟设备）验证注册与点播。
验收：`curl /api/devices` 能看到在线设备；`/api/play/start` 返回 4 种播放地址且 VLC 用 rtsp 地址能播。

**阶段 2 Web 前端**：登录 → 设备列表 → 分屏点播（WebRTC 优先）。
验收：浏览器 ≤ 2s 出图，停止后 ZLM 流释放（on_stream_none_reader 生效）。

**阶段 3 桌面客户端**：先出 Windows 可运行版（登录/设备树/9 分屏/云台），再适配麒麟/UOS 打包。
验收：Windows 双击安装包可用；提供 deb/rpm 包与构建文档。

**阶段 4 Android**：登录/列表/RTSP 播放/云台。
验收：真机点播 ≤ 3s 出图。

**阶段 5 打磨**：录像回放、断线重连、性能压测数据、部署文档定稿。

---

## 十、对 AI 的输出要求

1. **先输出**：架构设计文档（含时序图：注册、目录查询、点播、停止）+ 项目骨架目录树 + 数据库建表 SQL，等确认后再写实现代码。
2. 代码必须**完整可编译**，不省略、不写 `// TODO 伪代码`；关键逻辑（SIP 报文解析、FFmpeg 解码循环、WebRTC 信令协商）必须有充分注释。
3. GB28181 报文构造与解析要符合国标规范：Register/Digest 认证、Catalog、INVITE SDP（`v=0`、`s=Play`、`y=`SSRC 字段、`f=`字段可选）、BYE、Keepalive、Message 的 XML Body（GBK/UTF-8 编码都要兼容）。
4. 每阶段结束给出：自测步骤、已知限制、下一阶段计划。
5. 遇到 ZLMediaKit API 参数不确定时，按其官方 wiki（https://github.com/ZLMediaKit/ZLMediaKit/wiki）最新接口实现，并集中写在 `server/.../ZlmApiClient.java` 一处，便于我按实际版本调整。
6. 所有配置项（SIP 域、服务器 ID、收流端口范围、认证密码、ZLM 地址密钥）集中在配置文件，不硬编码。

---

## 十一、流生命周期管理与立体化巡航（强制要求，不做必出事故）

本项目含**立体化巡航**场景：多分屏定时轮巡（如 16 分屏每 60 秒切换一批视频）。长时间无人值守运行，以下规则必须全部落实，否则必然出现"连接占满、卡顿、内存泄漏"。

### 11.1 服务端：流的引用计数与自动回收
1. `gb_stream` 表维护**播放者引用计数**（多客户端看同一路流时复用同一 ZLM 流，不重复 INVITE 设备）；引用归零后延迟可配置时间（默认 5s，防止轮巡抖动重复 INVITE）再向设备发 BYE 并调 ZLM 关流。
2. **客户端流续约心跳**：客户端对正在播放的流每 15s 调 `POST /api/play/heartbeat {streamId}`；服务端对超过 45s（3 个周期）未续约的流执行强制释放（BYE + 关 ZLM 流）——解决客户端崩溃/断网导致的僵尸流。
3. **后台 Watchdog 定时任务**（每 30s）：对账三份数据——数据库流表、ZLM `getMediaList` 实际在线流、设备侧 INVITE 会话；不一致时以 ZLM 实况为准清理并记录告警日志。
4. **先停后播 + INVITE 重试**：对同一通道再次点播时，若存在旧流先复用/释放后再 INVITE；INVITE 失败（设备并发推流数达上限被 4xx/6xx 拒绝）按指数退避重试 3 次，并在响应中给出明确错误码（如 `CHANNEL_BUSY`）。
5. 新增 API：
   ```
   POST /api/play/heartbeat      流续约 {streamId}
   GET  /api/streams/session     查询当前客户端持有的流会话列表
   ```

### 11.2 ZLMediaKit 配置（写入部署文档，必须生效）
- `on_stream_none_reader` Hook 开启：无人观看超时自动关流，Hook 回调中同步发 BYE 给设备
- `rtp_proxy.timeoutSec` 适当调小（如 15s）：设备异常停止推流后及时释放收流端口
- 收流端口池 30000-30500 共 500 个，按 streamId 哈希分配，Watchdog 负责回收

### 11.3 巡航模式功能需求（桌面客户端 & Web 端必备）
1. **轮巡策略配置**：分屏布局（4/9/16）、每屏停留时长（10~600s）、批次切换方式（整批切换 / 单窗口轮巡）、通道分组（按设备/区域建巡航组）、巡航启停。
2. **切换策略（性能关键，必须实现）**：
   - **逐窗错峰切换**：整批切换时窗口间间隔 200~500ms 依次执行"停旧播新"，避免 16 个 INVITE 同时打到服务端和设备形成风暴；
   - **同屏复用**：切换后保留在屏上的通道不重新 INVITE，只调换窗口位置（换绑解码器到新窗口，不解码上下文重建）；
   - 切换期间旧流必须先收到服务端停止成功确认，再发起点播（同一通道）。
3. **客户端解码资源管理（长时间运行的生命线）**：
   - 全局解码线程池（大小 = 分屏数 + 2 备用），窗口与解码会话解绑，切换 = 停会话 + 开会话，UI 线程零阻塞；
   - 每次停止必须完整释放：FFmpeg 的 AVFormatContext/AVCodecContext/SWScale、SDL 纹理与 RenderTarget，任何路径（正常停止、切换、网络断、服务异常）都要走统一 `releaseSession()`，**禁止半释放**；
   - 长跑自检：内置内存与句柄数监控（任务管理器级别即可），连续运行内存增长 ≤ 50MB/24h。
4. **播放失败降级**：某通道 INVITE 失败或流超时，窗口显示离线占位图与原因，进入重试队列（60s 后重试），不影响其他窗口巡航节奏。

### 11.4 巡航场景验收标准
- 16 路 720P 整批轮巡（60s/批）连续运行 24 小时：无僵尸流（Watchdog 日志可查）、无摄像头连接占满报错、客户端内存增长 ≤ 50MB、无 UI 卡顿；
- 单次整批切换完成 ≤ 3s（从第一个窗口停旧到最后一个窗口出图）；
- 人为 kill 客户端进程后 45s 内，服务端自动回收该客户端全部流（BYE 已发、ZLM 流已关）；
- 摄像头并发推流数为 1 的设备，在轮巡中被两个不同批次使用时，切换成功率 100%（引用计数 + 先停后播保证）。

---

### 附：连接真实环境的关键参数模板（生成配置文件时引用）

```yaml
# server application.yml
gb28181:
  sip:
    domain: 3402000000          # SIP 域，按现场实际改
    server-id: 34020000002000000001
    server-password: 12345678
    port: 5060
    transport: UDP              # 同时监听 TCP
  media:
    zlm-base-url: http://127.0.0.1:8080
    zlm-secret: ${ZLM_SECRET}
    rtp-port-min: 30000
    rtp-port-max: 30500
  play:
    rtsp-ip: ${MEDIA_IP}        # 对外暴露的拉流 IP
    webrtc-ip: ${MEDIA_IP}
```

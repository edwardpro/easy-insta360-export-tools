# xInstaEasyExport — 技术需求与实现技术方案

版本：v0.2
日期：2026-12-19
状态：需求已确认（含真卡实测验证 §3.4、UI 规格 §9、文件名规则 FR4.8——源录制日期+导出时刻+时长秒）

---

## 1. 项目概述

一个跨平台的 Insta360 素材**快速预览 + 选段导出**工具：插入 SD 卡后自动识别 Insta360 文件，将分片录制归组为"完整视频"，用 LRV 低分辨率代理做连续预览（不物理合并、不额外占存储），在时间轴上标记需要的片段后从原始文件导出，可选分辨率档位（帧率保持源）。

- 第一阶段：桌面端 macOS / Windows / Linux
- 第二阶段：移动端 iOS / Android
- 技术栈：Qt 6（C++ + QML）

## 2. 需求可行性结论（先回答"现在能不能做"）

**结论：全部需求当前技术条件下均可实现，无阻塞性障碍。** 逐条确认：

| # | 需求 | 可行性 | 关键依据 / 风险 |
|---|------|--------|----------------|
| 1 | 插卡检测 Insta360 文件 | ✅ 可直接做 | `QStorageInfo::mountedVolumes()` 轮询 + 文件名/目录特征识别。Qt 无插拔事件信号，用 2s 轮询即可；可选平台原生事件增强 |
| 2 | 按时间轴归组分片、不落地合并 | ✅ 可直接做，真卡已验证 | "虚拟时间轴"纯内存数据结构；**卡级索引 fileinfo_list.list / trailer 的 FileGroupInfo.identify 为权威归组**（真卡 681 文件→21 组验证通过）；文件名+时间间隔阈值（默认 180s）仅作兜底 |
| 3 | LRV 连续预览 + 2/4/6/8 倍速 | ✅ 可做，有两处需实测 | Qt Multimedia（FFmpeg 后端）`QMediaPlayer::playbackRate` 支持任意正倍率；跨分片连续播放用双播放器预加载切换，切换点可能有 ≤200ms 间隙（预览可接受）；8x 解码性能与变调不变速需真机验证 |
| 4 | 时间轴选段导出原始内容 + 分辨率档位 | ✅ 可做，有一处产品限制 | FFmpeg 无损 concat（`-c copy`）或重编码；LRV 时间轴 → 原始文件时间映射；帧率保持源（仅提示）。**限制**：X 系列 INSV 是双鱼眼原始画面，不经 Insta360 MediaSDK 拼接导出的就是鱼眼画面；MediaSDK 仅支持 Win/macOS（无 Linux/移动端）。见 §8.6 分期策略 |
| 5 | Qt 跨平台，后续移动端 | ✅ 成立 | Qt 6.8 LTS 官方支持全部 5 个平台；架构上从第一天就隔离平台相关层。**注意**：后续要上 iOS/Android 应选 C++/QML 而非 PySide6（Qt for Python 移动端支持不成熟），见 §6 |

需要在拿到真实素材后验证的清单见 §13。

## 3. 领域知识摘要（方案的事实基础）

来自前期调研（官方 FAQ / ExifTool / telemetry-parser 逆向源码 / PhotoPrism 文档）：

### 3.1 文件体系
- `VID_*.insv`（X 系列全景）/ `VID_*.mp4`（Ace/GO 系列）：原片，标准 MP4 容器（H.264/H.265 + AAC）+ 尾部私有 trailer。
- `LRV_*.lrv`：低分辨率代理，同样是 MP4，内容与原片相同，可直接被 FFmpeg/Qt 播放。
- 命名：`{VID|LRV}_YYYYMMDD_HHMMSS_LL_NNN.{insv|mp4|lrv}`
  - `LL`：`00` 主镜头/主文件；`10` 第二镜头（X4 前 ≥5.7K 双文件机型）；`11`（旧）/`01`（X4+）LRV 代理
  - `NNN`：三位流水号
- **X 系列同一次录制的所有分片共享"录制开始时间戳"，流水号递增**；Ace/GO 系列实测每段有自己的时间戳（§3.4）。VID 与 LRV 靠相同时间戳+流水号（或内部 identify+index）配对。
- 画面布局三种：单文件双视频轨（X4/X4 Air/X5/X6）、双文件每镜头一个（旧机型 ≥5.7K）、单帧双鱼眼并排 2:1（旧机型 <5.7K）。

### 3.2 分片规则
- 官方：每 29 分 59 秒自动分段（防长文件损坏）。段间间隙 X4+ 约 0.3ms（无缝）；X2/X3 为 0~30s（**有真实内容缺口，任何工具都无法补回**）。
- 特定模式（循环录制等）产生更短的分片（真卡实测 60s/段）。归组算法不得假设固定段长。

### 3.3 文件内部分组标记（trailer）
- MP4 尾部 trailer：最后 32 字节 magic `8db42d694ccc418790edff439fe026bf`；新旧两代布局（旧：2 字节 ID + 4 字节 size；新：1 字节 record id + Offsets 表）。
- Metadata 记录（protobuf `ExtraMetadata`）含：
  - `FileGroupInfo { type, index, identify, total }`：组唯一标识、段序号、总段数 —— 权威归组依据
  - `first_frame_timestamp`、`continue_record_info[]`（每段首尾帧时间戳）—— 时间校验依据
- 参考实现：AdrianEddy/telemetry-parser（Rust，MIT/Apache-2.0，可移植解析逻辑）。

### 3.4 真卡实测验证（2026-12-19，Insta360 Ace，固件 v1.0.56_build1）

对实际插入的 SD 卡（681 个 VID + 681 个 LRV）完成了逐字节验证，结论：

1. **扩展名确认为 `.lrv`，卡上不存在任何 `.lra` 文件**。
2. **单镜头机型命名无镜头码**：`VID_YYYYMMDD_HHMMSS_NNN.mp4` / `LRV_YYYYMMDD_HHMMSS_NNN.lrv`（Ace/GO 系列）。正则必须兼容"有/无镜头码"两种形态。**`DCIM/Camera01/02/03…` 是顺序启用的目录（写满/切换后递增），不是固定用途**——本卡 Camera01 为空、Camera02 活跃；扫描必须遍历所有 `Camera*` 目录（乃至 DCIM 全目录），不能硬编码任何单个目录。
3. **实测分片为 60 秒/段**（660/681 段时长 60s，其余为尾段），全部为**循环录制**（`SubMediaType=12 VideoLooprecording`），并非 3 分钟；归组算法与段长无关的设计得到验证。
4. **相机在卡上维护全局索引 `DCIM/fileinfo_list.list`**（注意文件名是 fileinfo_list，不是 filelist_info；卡上无其他索引文件）：
   - **用途**：相机维护的卡级媒体目录（protobuf，`repeated Entry {1: path, 2: ExtraMetadata}`），让相机/App 不逐个打开 MP4 就能枚举全部素材及元数据——快速浏览、相册管理、循环录制覆盖管理。每次录制后更新（实测 mtime = 最后一次录制结束时刻）。
   - **覆盖范围实测**：与磁盘 VID 文件 1:1 完全一致（681/681，无过期条目、无遗漏）；**只含 VID，不含 LRV**。每条 ~1.2KB，含 40+ 字段：机型/固件/序列号、`creation_time`（**YYYYMMDDHHMMSS 整数，非 epoch**）、`total_time`（秒）、文件大小、分辨率/帧率/FOV、镜头标定 offset、`first_frame_timestamp`（微秒单调时钟）、GPS/陀螺仪摘要、`FileGroupInfo` 等。
   - **这是最权威的归组数据源，一次读取即可归组全卡，无需逐文件解析 trailer。**路径字段自带 CameraNN 目录，跨目录归组天然正确。
5. **单文件 trailer 同样携带 `FileGroupInfo`**（VID 与 LRV 均有，magic 验证通过）：
   - `identify` = 该组第一个 VID 的卡路径（如 `/DCIM/Camera02/VID_20210223_235142_001.mp4`）
   - `index` 在 VID/LRV 间交替递增：**VID=0, 同段 LRV=1, 下一段 VID=2, LRV=3…** → LRV↔VID 配对可直接用 `identify 相同 + index 相邻`，不依赖文件名
   - 循环录制 `total=0`（段数不定），`total` 校验仅对普通录制有意义
6. **时间间隔兜底规则实测出真实缺陷**：本卡两次录制之间仅隔 52s（停止后立即重开），180s 阈值会把 21 组误并为 20 组；10s 阈值才与 identify 完全一致。**结论：identify 可用时必须以它为准，时间间隔仅作无索引/无 trailer 时的兜底**（段间正常间隙实测 ≈1s）。
7. 文件本体符合预期：VID = HEVC 1920×1080@50 + AAC（60s ≈ 479MB）；LRV = H.264 1280×720@25 + AAC（60s ≈ 39MB）；两者均为标准 MP4 + 尾部 magic `8db42d694ccc418790edff439fe026bf`，ffprobe 直接可读。
8. **官方 MediaSDK 提供文件识别/校验 API**：`GetMediaFileInfo(const std::vector<std::string>&, MediaFileInfo&)`（`ins_common.h`），返回 `media_type/width/height/fps/bitrate/duration_ms`，解析失败返回 `false`；错误码 `E_FILE_TYPE_UNSUPPORT(11)` 表示不支持的文件类型。可作为集成 SDK 后的官方校验通道（仅 Win/macOS）。

## 4. 功能需求（FR）

### FR1 SD 卡检测与素材识别
- FR1.1 监听可移动存储挂载/卸载（轮询周期 ≤2s），发现新卷后自动扫描。
- FR1.2 识别 Insta360 卡：`DCIM/CameraNN`（Camera01/02/03… 顺序启用，遍历全部）或任意目录下存在匹配 `VID_*.{insv,mp4}` / `LRV_*.lrv` / `IMG_*.insp` 命名模式的文件；优先读 `DCIM/fileinfo_list.list` 卡级索引。
- FR1.3 展示卡容量、素材数量、总时长估算；支持多卡/多目录。
- FR1.4 提供"手动选择文件夹"入口（无卡开发调试、素材已拷贝到硬盘的场景）。
- FR1.5 卡拔出时优雅停止播放/导出任务并提示，不崩溃。

### FR2 分片归组（虚拟完整视频）
- FR2.1 将分片归组为 Recording（逻辑完整视频），**不做任何物理合并/转码落地**。
- FR2.2 归组规则（三层，详见 §8.2；优先级依据真卡实测 §3.4）：
  1. **内部标记（权威）**：`DCIM/fileinfo_list.list` 卡级索引或单文件 trailer 的 `FileGroupInfo.identify/index` → 同 identify 即同组；
  2. 文件名规则：时间戳 + 镜头码（如有）相同、流水号连续 → 同一 Recording；
  3. 时间间隔规则（兜底）：相邻段实际时间间隔 > 阈值（默认 180s，可配置）→ 判为新的 Recording。**实测警示**：停止后立即重开的两次录制间隔可小至 52s，间隔规则会误并——仅在无内部标记时使用，且 UI 允许手动拆分/合并组。
- FR2.3 LRV 与 VID 分片一一配对；缺 LRV 时降级用 VID 预览（提示性能可能下降）；缺 VID 时该组标记"仅预览，不可导出原画"。
- FR2.4 每个 Recording 呈现：开始时间、总时长、段数、分辨率、机型（来自卡级索引，缺索引时 trailer/ffprobe）、缩略图。
- FR2.5 双镜头机型（`_00`/`_10` 成对）：Phase 1 预览用 LRV（已是合成画面），导出策略见 §8.6。
- FR2.6 左栏右键菜单"删除原始文件"：二次确认对话框（展示录制时间/段数/文件数/总容量 + 不可恢复警示）→ 确认后永久删除该组全部 VID+LRV 并刷新列表；导出进行中拒绝删除；正在播放该组时先停止播放。只删该组文件，绝不触碰索引与其他组（无头测试 tst_delete 验证）。

### FR3 预览播放器
- FR3.1 基于 LRV 的连续播放：跨分片自动衔接，用户感知为一条完整视频。
- FR3.2 基本控制：播放/暂停、逐段/跨段 seek、进度条、音量、时间显示（全局时间轴时间）。
- FR3.3 倍速：1x / 2x / 4x / 6x / 8x / 15x / 20x 档位按钮 + 快捷键（数字键 1/2/4/6/8，9=15x，0=20x）；倍速下进度条与时间显示按媒体时间推进。预加载按"真实时间 1.5s"提前量触发，任意倍率下跨段衔接一致。
- FR3.4 倍速音频：默认变调不变速（保音调）；提供关闭开关；≥4x 可自动静音（可配置）。
- FR3.5 键盘快捷键：空格播放/暂停，←/→ ±5s，J/K/L，数字键切倍速。

### FR4 时间轴与选段导出
- FR4.1 时间轴显示：分片边界刻度、缩略图条、当前播放位置、IN/OUT 选段手柄。
- FR4.2 选段：拖拽手柄或 I/O 快捷键设定导出范围（可跨分片）；显示选段时长。
- FR4.3 导出数据源必须是 **VID 原始文件**（非 LRV）。LRV 时间轴坐标 → VID 分片+局部时间的映射见 §8.6。
- FR4.4 导出模式（由分辨率选择隐式决定，§9.4）：
  - 选**源分辨率** → **无损快速**：`-c copy` 流拷贝拼接，切点对齐关键帧（或 smart-cut：仅首 GOP 重编码，Phase 2）。
  - 选**更低档位** → **重编码**：分辨率按阶梯 **源 → 2K(1440p) → 1080p → 720p → 540p**，只列出 ≤ 源高度的档位（例：4K 源出 4K/2K/1080p/720p/540p；1080p 源出 1080p/720p/540p）。**帧率保持源帧率**，对话框仅提示实际帧率数值，不提供修改。编码器（H.264/H.265 + 平台硬件加速）、质量（CRF/码率）、音频（拷贝/AAC）在高级折叠区。
- FR4.5 导出队列：多任务排队、进度条（百分比/速度/剩余时间）、可取消、失败重试与错误报告。
- FR4.6 导出前显示磁盘空间预估与目标路径冲突检查。
- FR4.7 360 素材提示：INSV 未拼接导出为双鱼眼画面时明确告知用户（见 §8.6 限制）。
- FR4.8 文件名自动生成（可编辑）：`{源录制日期}_{导出时刻YYYYMMDD-HHMMSS}_{时长秒}s.mp4`，冲突自动追加序号（§9.4）。
- FR4.9 **任务中心**：导出与删除统一为任务。顶栏右侧"任务"按钮（带进行中数量角标）打开右侧抽屉面板，展示本次启动以来的全部任务历史：类型图标、标题、状态（排队/进行中/完成/失败/已取消）、进度条、结果详情（输出路径/错误/删除文件数）、时间；进行中/排队任务可取消。**纯内存态，重启清零，不持久化**。导出支持排队（多任务依次执行）。TaskManager（QAbstractListModel）订阅 ExportEngine 的 task* 信号与 LibraryController 的 delete* 信号。

### FR5 跨平台
- FR5.1 Phase 1：macOS（Apple Silicon/Intel）、Windows 10+ x64、Linux x64（AppImage/Flatpak）。
- FR5.2 Phase 2：iOS / Android（架构预留，见 §10）。

## 5. 非功能需求（NFR）

- NFR1 存储：预览阶段零额外视频落地；仅缓存缩略图与元数据（目标 <100MB/卡）。
- NFR2 性能：1000 个文件的卡扫描+归组 <10s（ffprobe 并发、结果缓存）；预览起播 <1s；8x 倍速 LRV 播放不卡顿（目标，需实测）。
- NFR3 只读安全：对 SD 卡只读，任何写操作仅发生在用户指定导出目录。
- NFR4 许可：Qt LGPL（动态链接）；FFmpeg 发行版采用 LGPL 构建（不链 libx264/libx265，GPL 编码器用系统硬件编码器替代，或整体接受 GPL——发布前决策）。
- NFR5 i18n：**英语 / 法语 / 简体中文 / 日语 / 繁体中文**五种（Qt Linguist）；默认跟随系统语言，不支持则回退英语；可手动覆盖并持久化（§9.6）。
- NFR6 崩溃恢复：导出任务中断可续做（重新发起，不产生半成品损坏文件——写临时文件成功后改名）。
- NFR7 主题：浅色 / 深色 / 跟随系统三档，默认跟随系统，运行时可切换（§9.5）。

## 6. 技术选型

| 项 | 选择 | 理由与备选 |
|---|---|---|
| 框架 | **Qt 6.8 LTS，C++17 + QML（Qt Quick）** | 官方支持全部 5 目标平台。用户熟悉 PySide6，但 Qt for Python 不支持 iOS、Android 支持实验性——既然明确要上移动端，选 C++/QML；核心逻辑纯 C++ 无 UI 依赖，便于单测 |
| UI | QML + Qt Quick Controls（桌面风格自适应） | 时间轴等自绘控件用 QQuickPaintedItem / Canvas / ShaderEffect；移动端复用同一套 QML |
| 播放 | **Qt Multimedia** `QMediaPlayer` + `QAudioOutput` + `VideoOutput`（QVideoSink 绑定） | **实测修正**：Homebrew Qt 只编了 darwin（AVFoundation）后端，无 FFmpeg 后端插件；AVFoundation 不认 `.lrv/.insv` 扩展名 → 用 **.mp4 扩展名符号链接**（零拷贝）暴露给播放器。8x 倍速与跨段切换已真卡实测通过。官方 Qt 发行版含 FFmpeg 后端，后续可切换 |
| 探测/导出 | **随包分发 ffmpeg + ffprobe 可执行文件**，QProcess 调用 | 比链接 libav* 简单且隔离崩溃；ffprobe `-show_format -show_streams -of json` 取时长/编码参数；导出用 `-progress pipe:1` 解析进度。备选：直接链 libavcodec（Phase 2 移动端再评估） |
| 元数据缓存 | SQLite（Qt SQL） | key = (路径, size, mtime)，缓存 ffprobe 结果与缩略图索引 |
| 索引/trailer 解析 | 自研 C++ 手写 protobuf wire-format（参照 telemetry-parser 字段定义） | M1 解析卡级索引 fileinfo_list.list；Phase 2 解析单文件 trailer；无需 protobuf 依赖 |
| 构建 | CMake + Qt Creator / CI（GitHub Actions 三平台矩阵） | vcpkg 或系统包管理依赖 |
| 360 拼接（可选 Phase 3） | Insta360 Desktop MediaSDK（Win/macOS） | 官方 SDK，需申请；Linux/移动端不可用，作为可选插件而非核心依赖 |

## 7. 架构设计

```
┌────────────────────────── QML UI ──────────────────────────┐
│ 左栏视频组列表   右栏播放器(时间轴/倍速/IN-OUT)   导出对话框 │
└──────────────┬─────────────────────────────────────────────┘
               │ Q_PROPERTY / signals（ViewModel 层）
┌──────────────┴──────────── core（纯 C++，无 UI 依赖）────────┐
│ VolumeWatcher     卡挂载轮询/识别（平台抽象 StorageProvider） │
│ Scanner           目录扫描、文件名解析 → MediaFile           │
│ Grouper           归组算法 → Recording{segments[]}          │
│ ProbeService      ffprobe 并发探测 + SQLite 缓存             │
│ VirtualTimeline   全局时间 ↔ (segment, localTime) 双向映射   │
│ PlaybackController 双 QMediaPlayer 预加载切换、倍速、状态机   │
│ ThumbnailService  LRV 抽帧、磁盘缓存                        │
│ ExportEngine      时间映射→ffmpeg 命令生成、队列、进度解析    │
│ CardIndexReader   fileinfo_list.list 解析（M1 权威数据源）    │
│ TrailerReader     单文件 trailer 兜底解析（Phase 2）          │
└────────────────────────────────────────────────────────────┘
```

### 7.1 数据模型

```cpp
struct MediaFile {          // 一个物理文件
    QString path; Kind kind;        // VID / LRV / IMG / OTHER
    QDateTime stamp;                // 文件名时间戳（录制开始）
    int lensCode;                   // 00 / 10 / 01 / 11
    int seq;                        // 流水号
    qint64 size; QDateTime mtime;
    ProbeInfo probe;                // duration, w/h, fps, codec（缓存）
    IndexMeta idx;                  // 来自 fileinfo_list.list（可空：拷贝素材无索引）
};
struct Segment {            // 一"段"= 配好对的 VID+LRV
    MediaFile *vid, *lrv;           // 可为空（缺配对）
    qint64 durationMs;              // 以 VID 为准，缺 VID 用 LRV
    qint64 startOffsetMs;           // 在 Recording 虚拟时间轴上的偏移
};
struct Recording {          // 逻辑完整视频
    QList<Segment> segments;
    QDateTime start; qint64 totalMs;
    QString groupIdentify;          // 来自卡级索引（M1）或 trailer（兜底）
    bool complete;                  // total>0 时校验段数（循环录制 total=0 跳过）
};
```

### 7.2 线程模型
- 主线程：UI + QMediaPlayer（Qt Multimedia 要求）。
- Worker 线程池：扫描、ffprobe（QProcess 并发上限 4）、抽帧、导出进程管理。
- 所有跨线程通信走 signal/slot（queued）；数据模型只读快照传给 QML。

## 8. 关键实现方案

### 8.1 SD 卡检测（FR1）
- `QTimer` 2s 轮询 `QStorageInfo::mountedVolumes()`，按 `rootPath` 做差集得到挂载/卸载事件（Qt 无原生信号，轮询是官方推荐做法）。
- 新卷 → 优先读 `DCIM/fileinfo_list.list`；同时后台扫描 DCIM 下**所有** `Camera*` 目录及根目录两层（CameraNN 顺序启用，不可硬编码），正则 `^(VID|LRV|IMG|PRO_VID|PRO_LRV)_(\d{8})_(\d{6})_(?:(\d{2})_)?(\d+)\.(insv|mp4|lrv|insp|dng)$`（镜头码可选，兼容 Ace/GO 无镜头码形态；未知前缀也收集并标记）。索引与磁盘扫描结果交叉校验（实测两者 1:1 一致；不一致时以磁盘为准并标记索引过期）。
- 命中 Insta360 命名 ≥1 个 → 判定为 Insta360 卡，发 `cardDetected` 信号。
- 平台增强（可选）：Windows `WM_DEVICECHANGE`（QAbstractNativeEventFilter）、macOS DiskArbitration、Linux udev monitor——仅降低延迟，不影响正确性。
- 拔卡：卷消失 → 停止关联播放/导出，UI 标记离线。

### 8.2 归组算法（FR2）

输入：同一目录下的 MediaFile 列表。输出：Recording 列表。

```
0. 优先读 DCIM/fileinfo_list.list（protobuf 卡级索引，一次读全卡）：
   每条 Entry{path, ExtraMetadata} → identify/index/total_time/creation_time
   同 identify → 同一 Recording；LRV 用 identify + index±1 配对（VID 偶 / LRV 奇）
   索引缺失的文件 → 读单文件 trailer 的 FileGroupInfo 补齐
1. （无内部标记时）解析文件名 → (stamp, lensCode?, seq)；
   兼容两种形态：VID_date_time_LL_NNN（X 系列）与 VID_date_time_NNN（Ace/GO，无镜头码）
2. 按 lensCode 分桶（**不能按时间戳分桶**——Ace 每段时间戳独立，按戳分桶会把每段碎成单独组；实现期实测修正）；
   桶内按 (stamp, seq) 升序。
3. 桶内切分（时间间隔兜底规则）：
   segStart[i] = 索引 creation_time（YYYYMMDDHHMMSS 整数）或 MP4 mvhd creation_time
                 缺省回退 = stamp + Σ(前序段 duration)
   gap = segStart[i] - (segStart[i-1] + duration[i-1])
   若 seq 不连续 或 gap > gapThreshold(默认 180s，可配置) → 切开为新 Recording
   ⚠ 实测：重开间隔可小至 52s，此规则会误并；有 identify 时跳过本步
4. VID/LRV 配对：优先 identify+index；兜底同 (stamp, seq)，lensCode 00↔01/11、10↔11；
   双镜头机型 `_00`+`_10` 合成一个 Segment 的两个源文件。
5. 构建虚拟时间轴：startOffset 累加 duration（以 VID 时长为准）。
6. 完整性：total>0 时校验段数（循环录制 total=0，跳过）；缺段标记。
```

要点：
- **分片文件名时间戳语义因机型而异**：X 系列共享录制开始时间；Ace 实测每段有自己的时间戳。间隔判断一律用索引/容器 creation_time 或累计时长推算。
- 循环录制（type=12）段长实测 60s，普通录制 29:59——算法不假设段长。
- X2/X3 的 0~30s 真实缺口：gap 规则阈值 180s 不会误切；缺口在虚拟时间轴上表现为"段与段直接相连"（预览连续），UI 在时间轴上用黄色标记提示"此处原始录制存在缺口"。
- 归组结果允许用户手动拆分/合并（兜底误并的救济手段）。

### 8.3 元数据探测
- `ffprobe -v error -show_entries format=duration:stream=codec_name,width,height,avg_frame_rate,creation_time -of json <file>`。
- 并发 4，结果按 (path,size,mtime) 缓存 SQLite；二次插卡秒开。
- 时长精度：format.duration（容器级，秒级浮点）足够预览；导出切点用 stream duration + 关键帧表（`-skip_frame nokey -show_frames` 按需取，仅导出时）。

### 8.4 连续预览播放（FR3）

**双播放器预加载切换**（Qt Multimedia 无原生 gapless playlist）：

```
playerA(当前) playerB(预热)
状态机：
- 播放 segment[i] 时，当 剩余媒体时间 < 2s / playbackRate：
    playerB.setSource(segment[i+1].lrv)   // 预加载缓冲
    playerB.setPlaybackRate(rate); playerB.pause()
- playerA 到达段尾（position ≥ duration - 40ms 或 EndOfMedia）：
    videoOutput.mediaPlayer = playerB; playerB.play()
    playerA 角色互换，预加载 segment[i+2]
- 跨段 seek：全局时间 T → VirtualTimeline.locate(T) → (seg, localT)
    当前 player.setSource(seg.lrv); setPosition(localT)
```

- 切换间隙预期 0~200ms（LRV 小、本地卡/SSD 预加载快）。**这是预览，不是导出**，可接受；若实测明显，优化手段：提前预载量、`QMediaPlayer::setLoops` 无关、必要时改用单 FFmpeg 自定义 demux（concat 协议 `concat:f1|f2` 通过 QIODevice 喂给播放器——备选，不首选）。
- 倍速：两个 player 同步 `setPlaybackRate(2/4/6/8)`。FFmpeg 后端支持任意正倍率；保音调依赖后端 time-stretch（signalsmith-stretch），所选 Qt 版本若无 pitch 补偿开关则 ≥4x 默认静音规避刺耳变调。
- 8x 性能：LRV 分辨率低（典型 ≤1440×720@30 → 8x≈240fps 解码），软解可行但不保证；风险预案见 §11。
- 全局进度条/时间显示由 VirtualTimeline 统一换算，与单段 position 解耦。

### 8.5 时间轴与缩略图（FR4.1）
- 抽帧：`ffmpeg -ss t -i file.lrv -frames:v 1 -vf scale=160:-1 out.jpg`，每段首帧 + 每 30s 一帧；磁盘缓存（NFR1 限额，LRU 清理）。
- QML 时间轴：缩略图条 + 段边界刻度 + 缺口警示标记 + IN/OUT 手柄（拖拽吸附到帧）+ 播放头。虚拟化渲染（只画可见区）。

### 8.6 导出引擎（FR4.3–4.7）

**时间映射**：预览时间轴基于 LRV，但 LRV 与 VID 段时长可能有微小差异 → **导出时间轴独立重建**：用 VID 段时长构建同构映射；用户在预览轴选的 [IN,OUT] 按比例换算到 VID 轴（段边界对齐，段内线性映射），保证选段内容一致。

**命令生成（重编码模式示例）**：
```
ffmpeg -f concat -safe 0 -i segments.txt \
  -ss <IN'> -to <OUT'> \
  -vf scale=-2:<H> \
  -c:v h264_videotoolbox|hevc_nvenc|libx264(视许可) -b:v|crf <Q> \
  -c:a aac -b:a 192k -movflags +faststart \
  -progress pipe:1 out.tmp.mp4   → 成功后改名
```
- 无损模式：`-c copy`，IN 点吸附到 ≤IN 的最近关键帧（UI 显示实际切点偏差）；OUT 点同理。精确无损剪切（smart-cut）列为 Phase 2。
- 多段先按映射裁剪出涉及的段（copy 到临时文件）再 concat，或直接 concat 全组后 `-ss/-to`（简单但 seek 大文件慢；默认前者）。
- 硬件编码器探测：启动时 `ffmpeg -encoders` + 平台判断（VideoToolbox / NVENC / QSV / VAAPI），失败自动回退软编。
- 进度：解析 `-progress pipe:1` 的 out_time_ms / speed → 百分比、ETA；取消 = kill 进程 + 删临时文件。
- 空间预估：无损=Σ段大小×选段比例；重编码=码率×时长×1.2 余量；不足则阻止并提示。

**360 素材的产品限制与分期**：
- Ace/GO 系列 `VID_*.mp4`：普通平面视频，导出即所得，无限制。
- X 系列 INSV：FFmpeg 只能导出**双鱼眼原始画面**（未拼接、未防抖）。Phase 1 接受此限制并在 UI 明示"导出为原始鱼眼画面，如需拼接/防抖请用 Insta360 Studio"；同时提供"导出原始分片（逐段 copy，保留 trailer）"选项，让用户拿去 Studio 处理——这保住陀螺仪/标定元数据，是无 SDK 时最实用的路径。
- Phase 3（可选）：接入 Insta360 Desktop MediaSDK 做拼接+防抖导出（仅 Win/macOS，需向官方申请 SDK；Linux 保持鱼眼/原样导出）。

### 8.7 卡级索引 `fileinfo_list.list` 设计（M1 核心数据源）

#### 8.7.1 文件作用与在本工具中的用途

`DCIM/fileinfo_list.list` 是**相机固件维护的卡级媒体目录**（实测 §3.4）：相机/App 靠它不逐个打开 MP4 即可枚举全部素材与元数据，用于快速浏览、相册管理、循环录制覆盖管理；每次录制后由相机更新，与磁盘 VID 文件保持 1:1 同步。

本工具将它作为**第一数据源**，承担四个职责：

| 职责 | 说明 | 对应需求 |
|---|---|---|
| 卡识别 | 文件存在且可解析出 Insta360 机型字符串 → 高置信判定 Insta360 卡 | FR1.2 |
| 权威归组 | `FileGroupInfo.identify` 相同即同一次录制，`index` 排序；替代时间间隔猜测 | FR2.2 |
| 元数据直供 | 时长/分辨率/帧率/创建时间/机型直接来自索引，**免去全量 ffprobe**（仅索引未覆盖或导出需关键帧表时才探测） | NFR2 |
| VID/LRV 配对 | LRV 不在索引中，但 trailer 内 identify 与 VID 相同、index 恰 +1；磁盘扫描出的 LRV 按此配对 | FR2.3 |

#### 8.7.2 文件结构（实测逆向，protobuf wire-format）

```protobuf
message CardIndex { repeated Entry entries = 1; }
message Entry {
  string path = 1;            // 卡路径，如 /DCIM/Camera02/VID_..._001.mp4（自带 CameraNN 目录）
  ExtraMetadata meta = 2;     // 与单文件 trailer 内 Metadata 记录同构
}
// ExtraMetadata 本工具使用的字段（field number）：
//   1  serial_number        2  camera_type("Insta360 Ace")   3  fw_version
//   5  offset(镜头标定)      7  creation_time(YYYYMMDDHHMMSS 整数，非 epoch)
//   9  file_size            10 total_time(秒)                19 dimension(w,h)
//   20 frame_rate           24 first_frame_timestamp(µs 单调时钟)
//   26 file_group_info { 1:type(SubMediaType), 2:index, 3:identify, 4:total }
//   44 resolution_size
// 实测每条 ~1.2KB、40+ 字段；其余字段跳过不解析。
```

关键语义（实测确认）：
- **只索引 VID，不含 LRV**；LRV 信息一律来自磁盘扫描 + trailer/文件名配对。
- `identify` = 该组第一个 VID 的卡路径；`index` 在 VID/LRV 间交替（VID 偶、LRV 奇）。
- 循环录制（type=12）`total=0`（段数不定），不做段数校验；普通录制 total>0 时校验缺段。
- `creation_time` 为 YYYYMMDDHHMMSS 整数，需专门转换，不能当 epoch。

#### 8.7.3 解析实现

- 手写 protobuf wire-format 读取器（varint + length-delimited 两种 wire type 即可覆盖所用字段），**不引入 protobuf 依赖**；参考实现 `tools/parse_card_index.py`（已在真卡 681 条上验证）。
- 容错：未知字段跳过；单条解析失败跳过该条并计数；整体失败 → 走兜底链，不阻塞。
- **只读，绝不写回**（索引归相机固件管理，NFR3）。

#### 8.7.4 数据流与兜底链

```
插卡 → 读 DCIM/fileinfo_list.list
 ├─ 成功 → 索引构建 MediaFile 表（path/时长/分辨率/分组/机型）
 │        → 磁盘全量扫描交叉校验：
 │            磁盘有、索引无 → 磁盘扫描补入（标记"索引未覆盖"）
 │            索引有、磁盘无 → 丢弃条目（标记"索引过期"，循环覆盖/手动删除所致）
 │        → LRV 配对：trailer identify+index±1（优先）/ 文件名（兜底）
 │        → ffprobe 仅补探测索引未覆盖文件
 └─ 缺失/损坏（素材已拷出、非 Insta360 卡等）
          → 磁盘扫描 + 单文件 trailer FileGroupInfo（Phase 2）
          → 文件名规则 + 时间间隔阈值（最后兜底，UI 允许手动拆并组）
```

#### 8.7.5 缓存与失效

- 解析结果缓存 SQLite，key = (卷标识, 索引文件 size, mtime)；文件仅 ~800KB，每次插卡重读也仅毫秒级，缓存主要为二次打开提速。
- 索引 mtime 变化 → 缓存失效重解析。

#### 8.7.6 边界情况

- 素材拷贝到硬盘时索引可能未随行 → 兜底链必须始终可用（trailer 内 identify 是拷贝后仍可靠的归组依据）。
- 索引路径含 CameraNN 目录且目录顺序启用 → 以索引路径为准定位文件，磁盘扫描遍历所有 Camera* 目录。
- 同一 identify 的文件被用户部分拷贝 → 按实际存在的文件建组并标记缺段。

#### 8.7.7 验收标准

- 真卡：681 文件 → 21 组，与 identify 分组完全一致；LRV 配对 681/681。
- 注入测试：索引删一条/加一条幽灵条目/整体损坏 → 交叉校验与兜底链行为正确。
- 无索引目录（仅拷贝出的 VID+LRV）→ trailer/文件名兜底归组正确。

### 8.8 单文件 Trailer 解析（Phase 2 增强）
- 读文件尾 32 字节验 magic → 新格式走 Offsets 表 / 旧格式走 (u16 id, u32 size) 目录 → 取 Metadata 记录 → 读 field 26/24/94/98。实测 Ace 的 trailer 中 FileGroupInfo 可直接按 protobuf 模式定位。
- 用途：无卡级索引时的归组兜底；LRV 配对（identify+index）；陀螺仪/标定数据读取（为后续防抖/拼接预留）。
- 失败静默降级到文件名+时间规则，不阻塞主流程。

## 9. UI 设计（QML，macOS 系统设置风格）

**视觉语言（v0.3，对标 macOS System Settings）**：自定义 Qt Quick Controls 风格 `Mac`（src/style/Mac/，17 个控件委托）——按钮圆角 7px + 柔和投影（MultiEffect）、悬停/按压态分级；所有控件内置 padding 留白；边界线为发丝级（windowText 8% 透明度），分隔线 1px；弹窗/菜单圆角 10-12px + 扩散投影；滚动条细圆角、悬停加深。色板为 macOS 暖灰中性系（深色 #1e1e20/#232326/#2a2a2e，浅色 #f5f5f7/#ffffff），强调色系统蓝（深 #0a84ff / 浅 #007aff），语义色 danger/warn 跟随系统。风格通过调色板驱动（palette.*），深浅色即时切换。

### 9.1 总体布局：左右两栏，框架从简

```
┌────────────────────────────────────────────────────────────────┐
│ 顶栏：卡/目录来源 ▾   搜索(可选)        主题 ☀/☾   语言 ▾   设置 │
├───────────────┬────────────────────────────────────────────────┤
│ 左栏 视频组列表 │ 右栏 播放器                                     │
│ ┌───────────┐ │ ┌────────────────────────────────────────────┐ │
│ │ 第一帧缩略图 │ │ │                                            │ │
│ │           │ │ │              视频画面 (LRV)                 │ │
│ │ 00:43:00  │ │ │                                            │ │
│ └───────────┘ │ └────────────────────────────────────────────┘ │
│ ┌───────────┐ │  进度条(全局时间轴, 分片边界刻度, IN/OUT 标记)     │
│ │ 缩略图     │ │  ▶/⏸  00:12:34 / 00:43:00  速度[1x▾]           │
│ │ 01:17:00  │ │  [标记开始 I]  [标记结束 O]      [导出 ⬆]       │
│ └───────────┘ │                                                │
│    …(滚动)     │                                                │
└───────────────┴────────────────────────────────────────────────┘
```

- 单窗口、无多级页面跳转；左栏固定宽度（可拖拽调整，默认 ~280px），右栏自适应。
- 现代风格：圆角卡片、留白、无边框沉浸视频区；Qt Quick Controls + 自绘时间轴；动效克制（列表选中、对话框过渡）。
- 窗口最小 1024×640；左栏可折叠（纯播放模式）。

### 9.2 左栏：视频组列表（FR2 呈现）

- 每项 = 一个 Recording（归组后的完整视频）：**第一帧画面缩略图 + 下方时长**（HH:MM:SS）。
- 辅助信息（小字/角标，不喧宾夺主）：录制日期、段数；缺段/缺 LRV 警示角标。
- 单击 → 右栏加载并开始播放该组；当前项高亮。
- 列表按录制时间倒序；虚拟化加载（ListView + 缩略图异步）。
- 顶部来源切换：已识别的卡 / 手动选择的文件夹（FR1.4）。

### 9.3 右栏：播放器（FR3）

控制条元素（自左向右）：
- **进度条**：全局虚拟时间轴，显示分片边界刻度与缺口警示；点击/拖拽 seek（跨段映射 §8.4）。
- **播放 / 暂停**（单按钮切换，空格快捷键）。
- 时间显示：当前位置 / 总时长（媒体时间）。
- **速度选择**：下拉或分段按钮 1x / 2x / 4x / 6x / 8x（FR3.3）。
- **标记开始 [I]** / **标记结束 [O]**：在进度条上落 IN/OUT 手柄，高亮选中区间；可拖拽微调；再次点击同按钮或 Esc 清除。
- **导出按钮**：导出 IN–OUT 区间（未标记时默认整段，按钮 tooltip 说明）。
- 音量控制（次要位置）。

### 9.4 导出对话框（点击导出弹出，FR4）

模态对话框，自上而下：

1. **选段信息**（只读）：IN → OUT 时间、时长（秒）、涉及分片数。
2. **保存目录**：路径输入 + "浏览…"（QFileDialog）；默认上次目录；显示剩余空间与预估文件大小。
3. **文件名**（自动生成，可编辑）：
   ```
   {源录制日期}_{导出时刻timestamp}_{时长秒}s.mp4
   例：20210223_20261219-153045_125s.mp4
   ```
   冲突时自动追加 `_1`、`_2`。
4. **分辨率选择**（下拉，源为最大值，向下取标准档位）：
   - 档位阶梯：**源分辨率 → 2K(1440p) → 1080p → 720p → 540p**，只列出 ≤ 源高度的档位。
   - 例：源 4K → `4K(源) / 2K / 1080p / 720p / 540p`；源 1080p（本卡 Ace）→ `1080p(源) / 720p / 540p`；源 720p → `720p(源) / 540p`。
   - 源高度不在标准档位时首项显示"源 (WxH)"。
   - 选"源"→ 默认无损 `-c copy`（切点对齐关键帧，显示偏差提示）；选更低档 → 重编码（硬件编码优先，§8.6）。
5. **帧率提示**（只读文案）："当前视频实际帧率：50 fps"——导出保持源帧率，不提供修改（避免音画不同步与运动观感问题）。
6. 高级选项（折叠，默认收起）：编码器、质量 CRF/码率、音频、≥4x 预览静音等。
7. **导出 / 取消**；导出中对话框可关闭，进度转到右下角任务浮层（队列、可取消，FR4.5）。

### 9.5 主题：黑夜模式

- 三档：**跟随系统 / 浅色 / 深色**，默认跟随系统（Qt 6 `Qt.styleHints.colorScheme` 监听系统切换）。
- QML 统一 Theme 单例（颜色/圆角/间距 token），深浅两套 palette；视频区恒深色。
- 持久化到 QSettings。

### 9.6 多语言（i18n）

- 支持：**英语 en、法语 fr、简体中文 zh-CN、日语 ja、繁体中文 zh-TW**。
- 默认**跟随系统语言**（QLocale::system()），不在支持列表则回退英语；设置页可手动覆盖，持久化。
- 实现：Qt Linguist 工作流（`qsTr()` → lupdate → .ts 翻译 → lrelease .qm），QTranslator 运行时切换（无需重启，QML 绑定 retranslate）。
- 日期/时间/数字格式随 QLocale；文件名中的日期恒用数字格式不受 locale 影响。
- 翻译覆盖：UI 文案、导出对话框、错误提示、缺口/缺段警示文案。

### 9.7 设置页（轻量弹窗）

gap 阈值、缓存限额、快捷键一览、主题、语言、≥4x 静音开关、默认导出目录。

## 10. 跨平台与移动端演进

- **StorageProvider 抽象**：桌面实现 = QStorageInfo + 文件路径；iOS 实现 = 文档选择器/外部存储访问（Files app，Lightning/USB-C 读卡器）；Android 实现 = SAF（USB OTG）。core 层只依赖 `IVolume { listFiles, openStream, id }` 接口。
- **播放**：Qt Multimedia FFmpeg 后端在 iOS/Android 同样可用（Qt 6.5+），QML UI 直接复用；硬解后端差异由 Qt 屏蔽。
- **导出**：移动端 Phase 2 先只支持无损 copy 导出（ffmpeg 移动端构建体积/功耗可控），重编码/硬件编码后续评估；MediaSDK 无移动端 → 360 拼接导出仅桌面。
- **分发**：桌面 mac (dmg, 公证) / win (MSI, 签名) / linux (AppImage)；FFmpeg LGPL 二进制随包；移动端应用商店对 GPL 组件敏感 → 进一步支持 NFR4 选 LGPL 路线。

## 11. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| 双播放器切换间隙可感知 | 预览体验 | 提前预载、实测调参；预览语义上可接受小间隙；备选 concat 协议单流方案 |
| 8x 倍速解码卡顿（低配机） | FR3.3 | LRV 本身低分辨率；实测不达标则 8x 降为"抽帧快扫模式"（按 I 帧解码显示）并明示 |
| 变速保音调在所选 Qt 版本行为不明 | FR3.4 | M0 原型第一周验证；不可用则 ≥4x 默认静音 + 提示 |
| LRV 分片与 VID 分片不一一对应（真机可能出现） | 配对/映射 | 配对失败降级：预览轴直接用 VID 时长构建；M0 用真实卡验证 |
| mvhd creation_time 语义随固件不同（可能是录制开始而非本段开始） | gap 兜底规则误判 | 权威归组用卡级索引/trailer identify（已真卡验证）；gap 仅最后兜底且允许手动拆并组 |
| INSV 无法拼接（无 SDK/Linux） | 产品预期 | UI 明示 + "导出原始分片保 trailer"路径；Phase 3 MediaSDK 可选插件 |
| X2/X3 段间 0~30s 真实缺口 | 用户以为丢内容 | 时间轴黄色缺口标记 + 文案说明是录制时即缺失 |
| FFmpeg/Qt 许可 | 分发 | LGPL 构建 + 硬件编码器；发布前法务确认 |
| 其他机型素材未覆盖（X 系列双文件/长分片/段间缺口） | 归组泛化 | 已有 Ace 真卡；用 ffmpeg testsrc 合成各形态样本做单元/集成测试，遇到新机型回归 |

## 12. 里程碑

| 阶段 | 内容 | 验收标准 |
|---|---|---|
| **M0 技术验证**（1 周） | Qt Multimedia 播放 LRV 样本；双播放器切换；2/4/6/8 倍速+保音调；ffprobe/导出链路打通 | 合成样本连续播放切换间隙 <300ms；8x 可播；导出 1080p30 成功 |
| **M1 扫描归组**（1–2 周） | VolumeWatcher/Scanner/**CardIndexReader**/Grouper/ProbeService/缓存；素材库 UI | 插卡 2s 内识别；索引直读归组（真卡 681 文件→21 组，LRV 配对 681/681）；索引缺失/损坏兜底链正确；1000 文件 <10s |
| **M2 预览播放**（2 周） | PlaybackController/VirtualTimeline/时间轴/缩略图/倍速 UI | 跨 10+ 段连续播放；跨段 seek 正确；快捷键齐全 |
| **M3 导出**（2 周） | 时间映射/无损+重编码/队列/进度/取消/空间检查 | 选段导出内容与预览一致（抽帧比对）；无损模式 trailer 保留选项可用；三平台 CI 绿 |
| **M4 打磨发布**（1–2 周） | i18n、安装器、崩溃恢复、真实素材回归、trailer 解析增强 | 三平台安装包可分发；真实卡全流程通过 |
| **M5 移动端**（另立项） | StorageProvider iOS/Android 实现、UI 适配、copy 导出 | 读卡导入+预览+无损导出可用 |

## 13. 验证状态清单（2026-12-19 真卡实测后更新）

已验证（Insta360 Ace 真卡，详见 §3.4）：
1. ✅ 扩展名为 `.lrv`（无 `.lra`）；命名为 `VID_date_time_NNN.mp4` 无镜头码；目录 `DCIM/Camera02`。
2. ✅ 分片实测 60s/段（循环录制 type=12），非 3 分钟；LRV 与 VID 段数 1:1（681:681）。
3. ✅ `FileGroupInfo.identify` 在 VID 与 LRV trailer 中均填充；LRV index = VID index+1；`total=0`（循环录制）。
4. ✅ LRV 与 VID 段时长一致（均 60.000s），时间映射可直接按段对齐。
5. ✅ 卡级索引 `DCIM/fileinfo_list.list` 可一次解析全卡归组（参考脚本 `tools/parse_card_index.py`）。
6. ✅ 时间间隔兜底规则缺陷实锤：52s 重开间隔被 180s 阈值误并 → identify 必须优先。
7. ✅ MediaSDK 官方校验 API：`GetMediaFileInfo`（ins_common.h）。

仍待验证（需播放原型/其他机型素材）：
1. ✅ 已实测（2026-12-20，darwin 后端 + cocoa 平台）：LRV 经 .mp4 符号链接正常播放；8x 倍速正常（4s 推进 ~28s 媒体时间）；双播放器跨段切换正常（57s seek → 8x 跨过 60s 边界进入第 2 段）。注意：offscreen 平台下 AVFoundation 不加载媒体，播放测试必须用真实窗口服务。保音调行为待人工听感确认。
2. MP4 `mvhd creation_time` 语义（索引 creation_time 已确认为 YYYYMMDDHHMMSS 整数）。
3. X 系列 `_00/_10` 双文件、29:59 长分片、X2/X3 段间缺口（本卡为 Ace 循环录制，未覆盖）。
4. 普通录制（非循环）的 `total` 字段是否填充实际段数。

测试素材策略：Ace 真卡（681 文件）做端到端回归；另用 ffmpeg 合成样本（testsrc2 + sine，按 Insta360 命名切成 60s/3min/30min 段、构造 gap/重开/缺段场景、附加伪 trailer 与索引）覆盖其他机型形态的单元与集成测试。

## 14. 参考资料

- Insta360 官方分段录制 FAQ：http://onlinemanual.insta360.com/x6/en-us/operating-tutorials/storage/segmented-recording-qa
- INSV/LRV 官方说明：https://www.insta360.com/blog/tips/how-insv-vs-lrv-video-files-transfer-workflow.html
- .insv trailer 逆向：https://subethasoftware.com/2022/06/08/insta360-one-x2-insv-file-format/
- FileGroupInfo/ContinueRecordInfo 字段定义：https://github.com/AdrianEddy/telemetry-parser（src/insta360/）
- 文件命名与镜头配对：https://docs.photoprism.app/developer-guide/media/insta360/
- Qt QMediaPlayer（playbackRate）：https://doc.qt.io/qt-6.8/qmediaplayer.html
- Qt QStorageInfo（mountedVolumes）：https://doc.qt.io/qt-6.8/qstorageinfo.html
- Insta360 Desktop MediaSDK：https://github.com/Insta360Develop/Desktop-MediaSDK-Cpp

## 15. 实现状态（2026-12-19，M0+M1 首版完成）

### 已实现
- **工程**：CMake + Qt 6.12.1（Homebrew，实际安装版本高于方案的 6.8 LTS，API 兼容）；`scripts/build.sh` 一键构建。
- **core**：CardIndexReader（手写 protobuf wire 解析，真卡验证）、Scanner（双形态命名正则、全 Camera* 目录遍历）、Grouper（identify 权威 + 文件名/间隔兜底）、VirtualTimeline、ProbeService（ffprobe 并发 4 + 缓存）、VolumeWatcher（2s 轮询）、LibraryController、RecordingListModel、AppSettings。
- **播放**：PlaybackController 双 QMediaPlayer 预加载切换、1/2/4/6/8 倍速、≥4x 默认静音、IN/OUT 标记（按钮+快捷键+手柄拖拽）、全局进度条（分片刻度）。
- **导出**：ExportEngine 逐段裁剪→concat 合并→改名落地；源分辨率无损 copy / 低档重编码（VideoToolbox 硬编优先）；质量三档、音频拷贝开关；进度/取消/空间与冲突处理；文件名按 FR4.8 自动生成。
- **UI**：左右两栏（GroupList 缩略图+时长 / PlayerPane 播放器+时间轴+控制条）、导出对话框（目录/文件名/分辨率阶梯/帧率提示/高级折叠）、设置弹窗、深色/浅色/跟随系统、五语言（60 条文案全部翻译）。
- **测试**：`tst_core` 10 项全过，含真卡回归（`INSTA_CARD=/Volumes/Untitled`：1362 文件→21 组，681/681 配对）。

### 实现期修正（已回写本文档）
- 兜底归组按 lensCode 分桶而非时间戳（§8.2）——Ace 每段独立时间戳导致按戳分桶碎裂。
- 真卡 52s 重开案例中前段实为 5s 尾段，测试夹具已对齐。

### 待办（M2–M4）
- 播放切换间隙/8x 性能/保音调的交互实测（M0 验收项，需人工操作）。
- 时间轴缩略图条（当前仅进度条+分片刻度）；手动拆分/合并组 UI。
- SQLite 持久缓存（当前内存缓存）；导出队列多任务并行（当前单任务）。
- smart-cut 精确无损剪切；trailer 单文件解析兜底（Phase 2）；X 系列双镜头素材回归。
- 安装包/公证/CI 三平台矩阵（M4）。
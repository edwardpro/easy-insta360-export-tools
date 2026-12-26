# xInstaEasyExport

**Insta360 素材快速预览与选段导出工具** — 插卡即识别、分片自动归组、低分辨率代理连续预览、时间轴选段后从原片导出。
**A quick-preview & clip-export tool for Insta360 footage** — auto card detection, smart segment grouping, continuous proxy preview, and timeline-based clip export from the originals.

![主界面 Main window](docs/screenshots/01-main-dark.png)

---

## ✨ 功能 / Features

| 中文 | English |
|---|---|
| 插卡自动识别 Insta360 素材（读取相机卡级索引 `fileinfo_list.list`） | Auto-detect Insta360 cards on mount (reads the camera's card-level index) |
| 分片智能归组：内部 `FileGroupInfo` 标记优先，文件名/时间间隔兜底 | Smart segment grouping: internal `FileGroupInfo` markers first, filename/time-gap fallback |
| LRV 代理连续预览，跨分片无缝衔接，1/2/4/6/8/15/20 倍速 | Continuous LRV proxy playback across segments, 1–20× speed |
| 时间轴 IN/OUT 选段（快捷键 I/O、手柄拖拽） | Timeline IN/OUT clip marking (I/O shortcuts, draggable handles) |
| 导出：源分辨率无损拷贝 / 重编码（分辨率阶梯 源→2K→1080p→720p→540p，帧率保持源） | Export: lossless stream copy at source resolution, or re-encode (ladder source→2K→1080p→720p→540p, source frame rate kept) |
| 任务中心：导出/删除统一为任务，进度与结果可查，会话内历史、重启清零 | Task center: exports & deletes as tasks with progress/results, session-only history |
| 右键删除原始文件（二次确认，删净该组全部 VID+LRV） | Right-click delete of original files (double confirmation, removes all VID+LRV of the group) |
| 顶栏实时显示卡存储用量（已用/总量 GB） | Live card storage usage in the toolbar (used/total GB) |
| macOS 系统设置风格 UI：圆角带阴影控件、发丝边界、深浅色、五语言（中/英/法/日/繁） | macOS System-Settings-style UI: rounded shadowed controls, hairline borders, dark/light, 5 languages |

---

## 📸 界面截图 / Screenshots

| | |
|---|---|
| ![深色主界面](docs/screenshots/01-main-dark.png) **深色主界面** / Dark main window | ![浅色主界面](docs/screenshots/02-main-light.png) **浅色主界面** / Light main window |
| ![右键菜单](docs/screenshots/03-context-menu.png) **右键菜单** / Context menu | ![删除确认](docs/screenshots/04-delete-confirm.png) **删除二次确认** / Delete confirmation |
| ![导出对话框](docs/screenshots/05-export-dialog.png) **导出对话框** / Export dialog | ![任务中心](docs/screenshots/06-tasks.png) **任务中心** / Task center |

---

## 🚀 使用说明 / Usage

### 安装 / Install
1. 打开 `xInstaEasyExport.dmg`，把应用拖入 Applications。
   Open `xInstaEasyExport.dmg` and drag the app into Applications.
2. 首次打开如被 Gatekeeper 拦截：右键 → 打开（ad-hoc 签名）。
   If Gatekeeper blocks the first launch: right-click → Open (ad-hoc signed).

### 导入与预览 / Import & preview
1. 插入 Insta360 SD 卡（或点"打开文件夹"选择已拷贝的素材目录），左侧自动列出归组后的完整视频。
   Insert the Insta360 SD card (or use "Open Folder" for copied footage); grouped recordings appear on the left.
2. 点击任一视频组开始连续预览；用倍速下拉或数字键 `1/2/4/6/8/9/0`（9=15×、0=20×）快速过片。
   Click a recording to preview continuously; use the speed dropdown or number keys `1/2/4/6/8/9/0` (9=15×, 0=20×) to skim.
3. 空格播放/暂停，`←/→` ±5 秒，进度条点击/拖拽跨段跳转。
   Space = play/pause, `←/→` = ±5 s, click/drag the progress bar to seek across segments.

### 选段导出 / Mark & export
1. 在起止位置按 `I` / `O`（或"标记开始/结束"按钮）设定选段；只标一个点表示开放区间。
   Press `I` / `O` (or the Mark In/Out buttons) at the desired boundaries; a single mark means an open-ended range.
2. 点"导出"，在对话框中选目录、确认文件名（源日期_导出时刻_时长秒）、选分辨率档位。
   Click Export; choose the folder, confirm the auto filename (source-date_export-time_duration), pick a resolution tier.
3. 源分辨率 = 无损快速拷贝（切点对齐关键帧）；更低档位 = 重编码（硬件加速优先）。
   Source resolution = lossless fast copy (cuts snap to keyframes); lower tiers = re-encode (hardware acceleration preferred).
4. 进度与结果在右上角"任务"面板查看；导出中可取消。
   Watch progress/results in the top-right Tasks panel; running exports can be cancelled.

### 删除与设置 / Delete & settings
- 右键视频组 →"删除原始文件"→ 确认框显示段数/文件数/容量 → 永久删除该组全部 VID+LRV 并刷新列表。
  Right-click a recording → "Delete original files" → the confirmation shows segments/files/size → permanently removes all VID+LRV of that group and refreshes the list.
- "设置"中可切换主题/语言、调整归组间隔阈值、≥4× 静音开关。
  Settings let you switch theme/language, tune the grouping gap threshold, and toggle mute at ≥4×.

---

## 🛠 开发说明 / Development

### 环境要求 / Requirements
- macOS 12+（当前打包为 Apple Silicon arm64）/ macOS 12+ (packaged build is Apple Silicon arm64)
- Qt 6.5+（推荐 `brew install qt`）/ Qt 6.5+ (`brew install qt` recommended)
- CMake ≥ 3.21、Ninja、C++17 编译器 / CMake ≥ 3.21, Ninja, C++17 compiler
- `ffmpeg` / `ffprobe`（`brew install ffmpeg`，探测与导出引擎依赖）/ `ffmpeg`/`ffprobe` (probe & export engine)
- Python 3（图标与翻译工具）/ Python 3 (icon & translation tools)

### 构建与运行 / Build & run
```bash
./scripts/build.sh                 # 配置 + 构建 / configure + build
./build/xInstaEasyExport           # 运行 / run
```

### 测试 / Tests
```bash
./build/tst_core                   # 核心单元测试（解析/归组/时间轴/分辨率阶梯）
INSTA_CARD=/Volumes/<卡名> ./build/tst_core   # 附加真卡回归 / + real-card regression
./build/tst_delete                 # 删除功能无头测试 / headless delete test
INSTA_CARD=/Volumes/<卡名> ./build/tst_qml_flow  # QML 全流程（导出+删除+任务）/ full QML flow
./build/tst_screenshots docs/screenshots     # 生成 README 截图 / regenerate README screenshots
```

### 打包 / Packaging
```bash
./scripts/package_mac.sh           # macOS: .app + .dmg / macOS: .app + .dmg
pwsh -File scripts/package_win.ps1 -QtDir C:\Qt\6.8.3\msvc2022_64   # Windows: zip (+NSIS exe)
./scripts/package_linux.sh         # Linux: AppImage (tar.gz fallback)
```
- **macOS**：`macdeployqt` 后运行 `scripts/fix_frameworks.py` 修复 Homebrew 符号链接框架并内部化依赖；逐组件 ad-hoc 签名 + 严格校验；DMG 卷图标 `packaging/InstallerIcon.icns`。
  **macOS**: after `macdeployqt`, `fix_frameworks.py` repairs Homebrew's symlinked frameworks and internalizes deps; per-component ad-hoc signing + strict verify; DMG volume icon `InstallerIcon.icns`.
- **Windows**：`windeployqt` 部署 Qt/QML，bundling `ffmpeg.exe/ffprobe.exe`，产出便携 zip；装有 NSIS 时另出安装 exe（`packaging/installer.nsi`）。应用图标 `packaging/AppIcon.ico`。
  **Windows**: `windeployqt` deploys Qt/QML, bundles `ffmpeg.exe/ffprobe.exe`, produces a portable zip; with NSIS also a setup exe. App icon `AppIcon.ico`.
- **Linux**：组装 AppDir（二进制 + ffmpeg + desktop + 图标），有 `linuxdeployqt`/`linuxdeploy` 时出 AppImage，否则回退便携 tar.gz。图标 `packaging/AppIcon.png` + desktop 入口。
  **Linux**: stages an AppDir (binary + ffmpeg + desktop + icon); produces an AppImage when `linuxdeployqt`/`linuxdeploy` is present, else a portable tar.gz.
- **CI**：`.github/workflows/build.yml` 在 Windows / Linux 原生 runner 上构建打包并上传产物，打 `v*` 标签时附加到 Release；macOS 因该账户无 CI mac runner，改用本地 `scripts/package_mac.sh`（已验证）。
  **CI**: `.github/workflows/build.yml` builds & packages on native Windows/Linux runners, uploads artifacts, attaches them to `v*` releases; macOS uses local `scripts/package_mac.sh` (no CI mac runners on this account).

### 图标与翻译 / Icons & i18n
```bash
python3 tools/make_icon.py <底图.png> <输出.icns>   # 超椭圆圆角 + 全尺寸 icns / squircle mask + icns
cmake --build build --target update_translations   # 提取文案 / extract strings
python3 tools/fill_translations.py                 # 填充五语言 / fill 5 languages
```

### 项目结构 / Project layout
```
src/
  core/        扫描/索引解析/归组/时间轴/任务中心/设置 (C++，无 UI 依赖)
               scanning, card-index protobuf parser, grouping, timeline, task center, settings
  playback/    双 QMediaPlayer 预加载切换、倍速、IN/OUT (dual-player gapless-ish preview)
  export/      FFmpeg 导出引擎：排队/无损/重编码/进度/取消 (queue, copy/re-encode, progress, cancel)
  ui/          QML 界面 + Theme 单例 (QML views + Theme singleton)
  style/Mac/   自定义 Qt Quick Controls 风格（17 个控件委托）(custom controls style)
tests/         单元/无头/QML 全流程/截图工具 (unit, headless, QML flow, screenshot tools)
scripts/       build.sh / package_mac.sh / fix_frameworks.py
tools/         make_icon.py / fill_translations.py / parse_card_index.py
docs/          technical-design.md 技术方案 + screenshots/
```

### 技术要点 / Technical notes
- 归组权威来源是相机卡索引与 trailer 内的 `FileGroupInfo`（identify/index/total），时间间隔仅作兜底。
  Authoritative grouping comes from the card index / trailer `FileGroupInfo`; time-gap is fallback only.
- LRV/INSV 本质是 MP4；macOS AVFoundation 不认 `.lrv` 扩展名，播放通过 `.mp4` 符号链接零拷贝暴露。
  LRV/INSV are plain MP4; AVFoundation rejects `.lrv`, so playback exposes them via zero-copy `.mp4` symlinks.
- 导出时间轴独立于预览轴重建（按 VID 时长），保证选段内容一致。
  The export timeline is rebuilt from VID durations independently of the preview axis.

---

## ⚠️ 已知限制 / Known limitations
- X 系列 360 素材（INSV）未经 MediaSDK 拼接，导出为双鱼眼原始画面；如需拼接/防抖请用 Insta360 Studio（MediaSDK 集成为可选后续阶段）。
  X-series 360 INSV exports as raw dual-fisheye without MediaSDK stitching; use Insta360 Studio for stitched/stabilized output (MediaSDK integration is an optional later phase).
- 本项目采用 **GPL-3.0-or-later**，与随包 GPL 构建的 FFmpeg 及 LGPL 的 Qt 兼容。
  This project is **GPL-3.0-or-later**, compatible with the bundled GPL FFmpeg build and LGPL Qt.
- 删除为永久删除（不进废纸篓），确认框已明确提示。
  Deletion is permanent (no Trash); the confirmation dialog states this explicitly.
- 当前仅 arm64；Intel/通用二进制需另行构建。
  arm64 only for now; Intel/universal builds need a separate build.

---

## 📄 许可 / License
**GNU GPL-3.0-or-later** — 见 [LICENSE](LICENSE)。
**GNU GPL-3.0-or-later** — see [LICENSE](LICENSE).

SPDX-License-Identifier: GPL-3.0-or-later
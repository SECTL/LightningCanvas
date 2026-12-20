# 架构说明（阶段 5）

LightningCanvas 是一个二维无限画布的课堂批注 Demo。阶段 2 已经打通：
事件输入 → 纯 C++ 控制器 → 笔迹 / 视口 / tile 缓存 → Qt 渲染器；阶段 3 加入了
正式的应用外壳：底部浮动工具栏、工具选项、独立模式 / 翻页窗口、多页和托盘。

阶段 4 在此基础上加入了全屏透明置顶覆盖层、Windows 鼠标穿透、调整工具、两种
多指模式和中英文即时切换。阶段 5 加入了可打开 / 收起的工具面板、文件资源管理
器入口、`打开白板` 按钮、新的应用图标和托盘图标启动重试；平台层增加了移动存储
设备检测与 Shell 打开目录的能力。后续修正把白板模式切换和翻页从批注栏中移出，
改为左下角和右下角的两个独立窗口，并放大了左下角的软件 logo。

## 分层与依赖

```text
app/         组装：QApplication + AppController，AppController 持有两个 Qt 窗口
  └── qt/    Qt Widgets：AppController、WhiteboardWindow、FloatingToolbar、
             CanvasWidget、选项控件、QtCanvasRenderer（tile 位图）
        ├── render/     ICanvasRenderer 纯 C++ 渲染接口
        ├── platform/   平台接口；Win32 穿透实现在 platform/win/
        ├── i18n/       文本 key 表（纯 C++）
        └── core/       数据、笔迹、变换、手势、橡皮、命令、历史、tile 状态（纯 C++）
```

编译期依赖规则：

- `render`、`platform` 依赖 `core`；
- `qt` 依赖 `core`、`render`、`platform`、`i18n`、Qt Widgets 和 Qt SVG
  （Qt SVG 用于渲染橡皮的矢量指针资源、应用图标和小图标）；
- `i18n` 独立；
- **`core/` 不依赖 Qt、不依赖 Win32 API，只使用 C++ 标准库。**
- **`render/` 的接口不包含 Qt 类型。** Qt 实现放在 `qt/`。

| CMake 目标 | 目录 | 是否链接 Qt |
| --- | --- | --- |
| `lc_core` | `src/core/` | 否 |
| `lc_render` | `src/render/` | 否（接口目标） |
| `lc_platform` | `src/platform/` | 否（接口目标） |
| `lc_i18n` | `src/i18n/` | 否 |
| `lc_qt` | `src/qt/` | 是，`Qt6::Widgets` + `Qt6::Svg` |
| `LightningCanvas` | `src/app/` | 通过 `lc_qt` 间接使用 |
| `lc_core_tests` | `tests/` | 否 |

`lc_core` 是普通静态库，拥有自己的编译单元且没有 Qt 的 include 路径。
因此 `core/` 里误写 `#include <QString>` 会在编译 `lc_core` 时直接失败。

Qt 控件类一律不使用 `Q_OBJECT` / AUTOMOC，而是用 Qt 自带控件加 lambda、
`std::function` 回调和事件过滤器来连接状态；这样构建流程不需要运行 moc，
也适合当前的 MinGW + CMake 环境。

## 应用外壳（阶段 3–5）

`main.cpp` 创建 `QApplication`，设置 `quitOnLastWindowClosed(false)`，创建
`AppController` 并调用 `start()`。关闭任意窗口只会隐藏窗口或保持应用在托盘，
真正退出只能通过托盘的“退出”。

### Global 状态与装配

`AppController` 是唯一的应用级状态所有者：

- `WorkspaceMode`：`Whiteboard`、`DesktopPointer`、`DesktopAnnotating`；
- 当前工具（笔 / 面积擦 / 线擦 / 调整）；
- 笔颜色、笔不透明度、笔粗细；
- 面积擦宽度（线擦不使用宽度）；
- 单页 / 多页模式；
- `WhiteboardWindow` 和 `FloatingToolbar`。

界面语言由 `i18n::currentLanguage()` / `i18n::setLanguage()` 保存，默认中文；
切换语言后由 `AppController::setLanguage()` 让工具栏、白板提示、托盘菜单和设置
窗口重新读取文本。语言状态不持久化。

`FloatingToolbar` 不直接操作核心对象，而是通过 `std::function` 回调把用户操作
通知给 `AppController`：

- 工具切换、颜色、透明度、粗细；
- 橡皮宽度、橡皮模式 checkbox、清空；
- 模式滑块、上一页 / 下一页 / 选择页面；
- 鼠标 / 笔 / 退出白板；
- `打开白板` 按钮、工具面板里的 `打开设置`；
- 软件图标拖动由工具栏自己处理，不需要回传。

`AppController` 收到状态变化后，通过

- `applySettingsToAllPages()`：把当前工具、笔刷、橡皮宽度和多指模式同步到所有页面；
- `refreshToolbar()`：同步工具栏按钮、选项和页面文字；
- `handleCurrentCanvasStateChanged()`：更新清空 / 撤销 / 重做的启用状态；
- `handlePageChanged()`：在新建 / 切换页面后刷新工具栏。

### 白板窗口与多页

`WhiteboardWindow` 是独立的顶层 `QWidget`：

- 窗口标志：`Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint`，
  并设置 `WA_TranslucentBackground` 和 `WA_ShowWithoutActivating`；
- 几何位置：白板模式使用主屏幕的 `availableGeometry()`，桌面模式使用整个
  `geometry()`（全屏透明覆盖层）；不显示任务栏按钮；
- 桌面状态的背景由 `QtCanvasRenderer` 清成 `QColor(0, 0, 0, 1)` 而不是完全
  alpha=0：Windows 分层窗口会对透明像素做命中测试，alpha=1 才能让批注状态在
  透明区域也接收鼠标，同时又基本不可见；
- 每一页是一个页面容器，里面放一个 `CanvasWidget`。每个 `CanvasWidget` 持有
  自己的核心控制器、文档、撤销栈、视口和 tile 渲染状态；
- 初始只有一页；`addPage()` 创建新页面，`selectPage()` 切换当前页；
- 当前页变化时通知 `AppController`，由后者更新页面文字、工具按钮和选项；
- `CanvasWidget` 增加 `brush()` / `setBrush()` 门面，以及多指模式与透明背景 /
  穿透状态的门面，供 `AppController` 统一设置所有页面；
- `setDesktopOverlay(overlay, clickThrough)` 会：
  - 切换几何位置（工作区 vs 全屏）和每个画布的透明背景；
  - 通过 `platform::setWindowClickThrough()` 增删
    `WS_EX_TRANSPARENT`，实现鼠标穿透；
  - 在透明背景下隐藏画布操作提示；穿透状态清掉面积擦悬停预览，避免残留。

多页的实现放在 Qt 层，因为每一页对应一个独立的画布控件和渲染器；核心层仍保持
单文档语义，不引入页面列表。

### 浮动工具栏

`FloatingToolbar` 是主窗口：

- 窗口标志：`Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint`；
- `WA_TranslucentBackground` + `WA_ShowWithoutActivating`，用于圆角卡片和启动时
  不抢走白板焦点；
- 下半部分是一排 `QToolButton`，包含：软件图标（拖动把手）、鼠标、套索选、调整、
  笔、面积擦、线擦、清空、撤销、重做、数学绘图、打开文件、打开白板、工具、
  退出白板、隐藏；
- 批注栏工具按钮图标恢复为 22×22 逻辑像素（工具面板按钮同样是 22×22）；
  最左侧软件 logo 图标为 44×44，拖动按钮为 56×56；
- 上半部分由当前工具决定：
  - 笔：`PenOptionsWidget`（7 色 + 调色盘、透明滑条、粗细滑条）；
  - 面积擦 / 线擦：`EraserOptionsWidget`（粗细、面积擦 / 线擦 checkbox、清空）；
  - 调整：显示“单指平移 · 双指缩放旋转”提示；
  - 工具面板：`toolsPanel_`，由 `工具` 按钮打开 / 收起；
- 模式切换和翻页不在批注栏布局里，而是两个独立的顶层工具窗口；详见下节；
- 工具面板打开时，笔 / 橡皮 / 调整选项不显示；独立的模式 / 翻页窗口不受影响；
- 桌面指针模式下上半部分默认全部隐藏，下半部分只显示软件图标、鼠标、笔、
  打开白板、工具、隐藏；点击 `工具` 时上半部分临时显示工具面板；
- 桌面批注模式下上半部分恢复，下半部分恢复完整工具条，但隐藏“退出白板”；
- 透明桌面状态下的覆盖层鼠标穿透由 `WhiteboardWindow` / 平台层控制，工具栏
  本身始终是一个独立置顶窗口，所以在穿透状态下仍然可以点击工具栏；
- `retranslateUi()` 负责在语言切换后刷新工具栏文字、工具提示和各类选项文本；
- 工具栏所有按钮和复选框都设 `Qt::NoFocus`，鼠标点击后尽量把键盘焦点留在画布上，
  画布的 `Ctrl+Z` / `Ctrl+Y` 快捷键继续有效；
- 拖动：在软件图标上安装事件过滤器，记录按下时的全局坐标，移动时对顶层工具栏调用
  `move()`；因此拖动的是整个浮动窗口，而不只是图标。

工具面板的实现细节：

- `buildToolsPanel()` 创建 13 个 `QToolButton`，顺序为截图、保存、导入、
  视频展台、文件资源管理器、QQ、微信、钉钉、飞书、浏览器、点名、人脸抽取、
  打开设置；在导入后、浏览器后、人脸抽取后各插入一条竖向 `QFrame` 分隔线；
- 除文件资源管理器和打开设置外，工具按钮都不连接回调，保持可点击的占位状态；
- `fileExplorerButton_` 的状态由 `refreshRemovableDrive()` /
  `updateFileExplorerButton()` 更新；构造函数创建 1200ms 的 `QTimer` 轮询，
  打开工具面板时也会立即刷新；没有 U 盘时显示文件夹图标并打开“此电脑”，
  有 U 盘时显示 U 盘图标并打开第一个可移动盘的根目录；
- `工具` 按钮是 checkable 的；`setToolsPanelVisible()` 同步按钮 checked 状态、
  上方可见性、工具选项可见性和窗口几何；`setWorkspaceMode()` 会先关闭面板；
- 点击下方鼠标 / 工具 / 橡皮 / 打开白板等按钮时，工具栏会先关闭工具面板。
  因此设备轮询只影响工具面板，不会在普通书写时触发重排。

白板模式切换 / 翻页独立窗口：

- `buildAuxiliaryWindows()` 创建 `modeWindow_`（左下角）和 `pageWindow_`
  （右下角）；二者都是 `Qt::Tool | Qt::FramelessWindowHint |
  Qt::WindowStaysOnTopHint` 的顶层窗口，父对象是 `FloatingToolbar`，但它们不
  加入批注栏的布局；
- 两个窗口各自带一个 `QFrame` 卡片，复用批注栏的 QSS；模式窗口包含单页 / 多页
  标签、滑块和现有模式回调，翻页窗口包含上一页 / 页码 / 下一页；
- 模式窗口随白板模式和批注栏显示；翻页窗口只在白板模式且 `multiPage_` 为真时
  显示；进入桌面指针 / 桌面批注模式时两者隐藏。工具栏被显示 / 隐藏时，通过
  `showEvent()` / `hideEvent()` 同步这两个窗口；
- 两个窗口在 `positionAuxiliaryWindows()` 中按主屏幕 `availableGeometry()`
  的左右下角定位，底边和批注栏使用同样的 10 逻辑像素边距；
- `raiseFloatingWindows()` 会抬起批注栏和当前可见的两个控件窗口；
  `AppController` 用它在白板激活、白板内鼠标 / 触摸 / 滚轮事件之后恢复层叠，
  避免批注栏或角上的控件被白板盖住；
- 工具栏自身的位置使用 `positionAnchorCenterX_` / `positionAnchorBottom_`
  作为稳定锚点；尺寸变化时保持原来的水平中心和底边，拖动结束后更新锚点，打开
  工具面板时不会因为中间布局尺寸而横向跳动。

工具栏位置：

- 白板模式：工作区底部上方 10 个逻辑像素；
- 桌面模式：再向上让出一个底部任务栏的高度（通过
  `screen->geometry().bottom() - screen->availableGeometry().bottom()` 计算）；
- 尺寸变化时按锚点保持原水平中心 / 底边，并夹在工作区范围内。

工具栏不使用 `Q_OBJECT`，其按钮 / 复选框的 `clicked` 都连接到 lambda，再调用
`std::function` 回调。这样可以保持 CMake 构建不依赖 AUTOMOC。

### 通用滑条与选项

`OptionSliderWidget` 是相对独立的行控件：

```text
标签   −   [QSlider]   数值   +
```

- 范围、初始值、按钮步长由构造函数传入；
- 滑条的步长固定为 1，减号 / 加号按 `step` 修改；
- `setControlsEnabled()` 同时启用 / 禁用标签、滑条、数值和加减按钮（线擦禁用
  宽度控件时使用）；
- 笔的不透明度和粗细、橡皮的粗细都复用它；
- 数值标签和滑条设置了对象名，便于 UI 状态同步和临时自动化验证。

`PenOptionsWidget`：

- 7 个预设颜色：黑、红、橙、黄、绿、蓝、紫；
- 调色盘用 `QColorDialog` 选择自定义不透明颜色；该对话框强制使用
  `DontUseNativeDialog` 并带 `WindowStaysOnTopHint`，这样在白板窗口置顶时也不会
  被白板挡住；
- `透明` 的取值范围是 10–100（默认 100），值越大越不透明，映射为
  `alpha = round(value * 255 / 100)`；减号 / 加号步长为 5；
- 笔 `粗细` 的范围是 1–32（默认 3），单位是内容坐标，与面积擦的屏幕像素宽度不同；
- 颜色、透明度、宽度每一项变化都通知 `AppController`，再由它同步所有页面。

`EraserOptionsWidget` 继续复用阶段 2 的橡皮选项控件，现在内部也改用
`OptionSliderWidget`：

- 宽度范围 4–160，默认 24，步长 4，单位是屏幕逻辑像素；
- `面积擦` / `线擦` 两个 checkbox 互斥，并与下方工具按钮同步；
- 清空按钮效果等同于下方清空按钮，启用状态同步；
- 线擦模式禁用宽度控件。

### 桌面模式与透明覆盖层

`WorkspaceMode` 的语义：

- `Whiteboard`：不透明白底，占满工作区，显示完整工具栏，位置靠近工作区底部；
- `DesktopPointer`：同一次全屏透明覆盖层，鼠标穿透，显示简化工具栏并上移；
  不抢走下层窗口的激活；已有笔迹仍然显示在桌面上；
- `DesktopAnnotating`：全屏透明覆盖层，关闭穿透并接收输入，显示完整工具栏；
  点“鼠标”回到 `DesktopPointer`，点“笔”从 `DesktopPointer` 回来。

实现要点：

- 覆盖层与白板是同一个 `WhiteboardWindow`、同一组页面和同一份文档；切换模式
  只是改变背景、几何、穿透和工具栏形态，不会丢内容；
- 白板专用的模式切换窗口和翻页窗口不属于覆盖层，进入桌面模式时隐藏；回到白板
  模式且批注栏可见时重新显示；
- 覆盖层始终 `WindowStaysOnTopHint`；穿透通过
  `platform::setWindowClickThrough()` 增删 `WS_EX_TRANSPARENT`；
- `WhiteboardWindow` 使用 `WA_TranslucentBackground`；`QtCanvasRenderer::clear()`
  在覆盖层模式填充视觉上不可见但非零的 alpha（1/255），否则 Windows 分层窗口
  会把完全透明区域当成鼠标穿透，批注状态就无法在空白处接收输入；
- 工具栏和两个独立控件窗口都是置顶窗口，需要始终浮在覆盖层上面；`AppController`
  在 `QApplication` 上的事件过滤器会在白板激活、鼠标 / 触摸 / 手写笔 / 滚轮
  落入白板时调用 `toolbar_->raiseFloatingWindows()`；
- 设置窗口、颜色对话框、页面菜单、托盘菜单都设置 `WindowStaysOnTopHint`；
- 语言切换后也会把批注栏和独立控件窗口重新抬到覆盖层上面；
- 全屏几何固定使用主屏幕，多显示器不在当前范围。

### 托盘、设置和窗口层级

- `AppController` 创建 `QSystemTrayIcon`（图标为 `appIcon()`），它是
  `AppController` 的子对象；启动时直接调用 `show()`，并在事件循环启动后和
  1.2 秒后重试显示，不再只用 `isSystemTrayAvailable()` 作为门限；
- 托盘菜单是 `QMenu`，包含：显示 / 隐藏主窗口、白板模式、设置、退出；
- “显示 / 隐藏主窗口”切换的是浮动工具栏（主窗口）的显隐，不关闭白板；
- 设置窗口是亲子浮动工具栏的简易 `QDialog`，包含语言下拉框、简短说明和关闭按钮；
  它可以从托盘菜单或工具面板的 `打开设置` 进入；
  它设置了 `Qt::WindowStaysOnTopHint`，以便显示在当前置顶的覆盖层之上；
- 页面选择菜单、托盘菜单和颜色对话框也都设置 `WindowStaysOnTopHint`；
- 白板、批注栏和两个白板控件窗口都使用 `Qt::Tool`，所以任务栏只保留托盘图标；
  白板模式使用工作区所以任务栏可见，桌面模式使用全屏覆盖层并在鼠标状态下穿透，
  所以任务栏仍然可操作；
- 白板和批注栏都是置顶窗口；Windows 在点击白板时会把白板抬到同一置顶层里的
  批注栏上面；`AppController` 在 `QApplication` 上安装事件过滤器，在白板被激活、
  白板内发生鼠标按下 / 双击、触摸开始、手写笔按下或滚轮事件时，都会重新调用
  `toolbar_->raiseFloatingWindows()`，让批注栏和两个独立控件窗口始终浮在白板上方。
  事件过滤器只检查事件目标是否位于白板窗口内，不会拦截或消费事件本身；
- 平台穿透实现位于 `src/platform/win/WindowControlWin.cpp`，通过
  `platform::NativeWindowHandle` 接收 Qt 的 `winId()`；核心层不知道 Windows API。

Windows 11 可能把新注册的托盘图标放进任务栏的溢出区（`^`），这是系统行为；
程序里的 `QSystemTrayIcon` 对象仍然存在且可用。

Windows 的 UIPI 还会拒绝低完整性进程向 Explorer 添加通知区图标。开发机在
阶段 4 期间曾有工作区继承了 DSH 沙箱的 `Low Mandatory Level`，因此运行的
`LightningCanvas.exe` 是低完整性进程，`Shell_NotifyIcon(NIM_ADD)` 返回
`ERROR_ACCESS_DENIED`，托盘区不会出现图标。用管理员终端把工作区恢复为
Medium 完整性（见 README 的“托盘图标看不到时”），或把 exe 放到普通目录启动，
即可正常注册；应用代码不需要针对这个系统限制修改。

## 输入与控制器

`core/PointerEvent.h` 是纯 C++ 的输入事件契约：

- `id`（pointerId）、`phase`（Down / Move / Up / Cancel）；
- 屏幕逻辑坐标、压力、`timeSeconds`、`kind`（Mouse / Touch / Pen）。

`qt/CanvasWidget` 是当前唯一的输入适配器：它把 Qt 鼠标事件翻译成
`PointerKind::Mouse`，把 `QTouchEvent` 翻译成 `PointerKind::Touch`
（Qt 的触控点 id 整体 +1，避免和鼠标使用的 0 冲突），再交给
`core::CanvasController`。控制器只认识这个纯 C++ 契约，所以可以在没有 Qt 的
核心测试里完整验证手势状态机。将来接入其它输入源时，只需要再写一个事件翻译器。
每一个页面都有自己的 `CanvasWidget` 和 `CanvasController`。

一次 `QTouchEvent` 里可能同时包含多根手指的位置变化。`CanvasWidget` 用
`beginTouchFrame()` / `endTouchFrame()` 包住这一帧的所有触控点，双指手势只按
这一帧的最终位置更新一次。否则两指同时移动会被拆成两次中间缩放 / 旋转，
纯平移也会误触发 tile 矢量回退。

控制器规则：

- 单指 / 鼠标左键按当前工具处理：笔在 `activeStrokes_[pointerId]` 开始一条活跃笔迹；
  移动追加点；抬起时 `finish()` 压平成 `Stroke`、加入 `Document`，并把包围盒
  覆盖到的 tile 标脏。活跃笔迹按 256 点一个 chunk 存储。
- 橡皮工具：单指 / 鼠标按下开始一个 `EraseSession`，记录按下时的工具、宽度
  （屏幕逻辑像素）和上一位置；移动时逐步擦除，抬起时收尾。
- 双指：第二根手指按下时先结束正在进行的橡皮拖拽、提交尚未完成的单指笔迹，
  **绝不取消**已写内容；然后才进入 `TwoFingerGesture`。
  中点位移 → 平移，两指距离变化 → 缩放，连线角度变化 → 旋转。
- 任意指针按下都会先停止正在进行的惯性。如果这一下恰好是在停止惯性，
  该指针被标记为“仅按住”，直到抬起前都不会落笔或擦除。
- 双指先后抬起时，先记住松手速度；只有最后一根手指离开且仍在很短的
  时间窗口内，才开始平移惯性。还有手指在屏幕上时不会滑动画布。
- 双指手势结束后，剩下的手指必须全部抬起，才会恢复单指书写，避免误画。
- 手势进行中的缩放会让 tile 位图分辨率过时：控制器切换到矢量回退，
  手势结束时统一 `invalidateAll()`，下一帧再按新分辨率重建位图。
- 只要手势、活跃笔迹、橡皮拖拽或撤销宏还在进行，`undo()` / `redo()` /
  `clearDocument()` 就会被拒绝，避免在交互中途改坏历史。
- 调整工具：鼠标左键 / 单指按下会开始一个平移会话，移动时直接改
  `viewport_.transform()` 的平移；抬笔时用 `VelocityTracker` 估算速度并启动
  平移惯性。调整工具不产生笔迹，也不使用橡皮宏；调整会话未结束时撤销 / 重做 /
  清空会被拒绝。

模式滑块会把 `multiFingerWrite_` 同步给所有页面：

- 单页“无限单页，多指移动”：当前行为不变，单指使用当前工具，双指进入
  `TwoFingerGesture`；
- 多页“多页切换，多指书写”：当前工具是笔 / 橡皮时，每个触点独立开始自己的
  笔迹 / 橡皮会话，不进入双指手势；因此多指可同时书写 / 擦除，画布不会被双指
  自动移动。调整工具仍然进入双指手势，用于缩放 / 旋转。

笔工具双指平移的竖直锁定由 `TwoFingerGesture::PanConstraint` 控制：

- 控制器给笔 / 橡皮工具传入 `SnapVerticalWithin10Degrees`；
  调整工具传入 `PanConstraint::Free`，不做竖直锁定。
- 累计位移达到 8 个逻辑像素后判定一次方向；若与竖直线夹角 ≤ 10°
  （向上、向下都算），本次手势余下时间的平移只保留竖直分量。
- 未满 8 像素的位移先暂存，判定时一次性补上；这样不会因为触控抖动在开头丢方向。
- 判定为竖直后，本次手势不因后续手指倾斜而解锁；如果一开始超过 10°，
  本次手势保持自由二维平移。
- 判定为竖直时，`TwoFingerGesture::end()` 会把松手速度的横向分量清零，
  因此接上的惯性也只沿竖直方向滑动。

平台能力（Windows 透明覆盖层、鼠标穿透、托盘外面的系统级窗口层级等）通过
`platform/` 的纯 C++ 接口和 `platform/win/` 实现接入，不进入核心层和 UI 状态机。
当前实现了鼠标穿透所需的窗口扩展样式切换。

阶段 5 新增 `platform/FileExplorer.h`：

- `firstRemovableDrive()`：用 `GetLogicalDriveStringsW()` 枚举盘符，再用
  `GetDriveTypeW()` 找到第一个 `DRIVE_REMOVABLE` 盘，返回根目录的 UTF-8
  字符串；没有时返回空字符串；
- `openFileExplorerThisPc()`：通过 `ShellExecuteW` 打开
  `explorer.exe shell:MyComputerFolder`；
- `openFileExplorerAt(path)`：通过 Shell 打开指定盘符或目录；
- Windows 实现放在 `src/platform/win/FileExplorerWin.cpp`；其它平台使用
  `FileExplorerFallback.cpp` 的空实现。

Qt 层由 `FloatingToolbar` 定时轮询 `firstRemovableDrive()` 并同步文件资源
管理器按钮的图标和提示；是否插入 U 盘不会进入核心层或应用级状态。

## 橡皮（面积擦 / 线擦）

`core/Tool.h` 定义当前单指针工具：`Pen`、`EraserArea`、`EraserLine`、`Adjust`。
工具在 pointer down 时决定本次交互；面积擦拖拽期间会固定当时的工具和宽度，
所以中途切换工具不会改变正在进行的擦除。线擦不使用橡皮宽度。

`core/Eraser` 是纯几何算法，所有命中判定都在**屏幕逻辑坐标**中进行：
先把笔迹线段通过当前 `Transform2D` 映射到屏幕，再和指针路径比较。
这样画布缩放、旋转后橡皮仍然保持屏幕方向的轮廓，且宽度单位保持直观
（屏幕逻辑像素），不会因为放大画布把黑板擦一起放大。

- **面积擦** `Eraser::eraseArea`：
  - 外轮廓就是 ICC-CE 黑板擦图片的轮廓：宽 = `粗细`，高 = `粗细 × 56/38`，
    外圆角半径 = `粗细 × 4.5/38`；比例常量是 `core::kAreaEraserHeightOverWidth`
    和 `core::kAreaEraserCornerRadiusOverWidth`；
  - 一次指针步骤（从上一个位置到当前位置）扫过的形状是两个端点处圆角矩形的
    凸包，也就是“凸轮廓 + 指针线段”的 Minkowski 和；控制器每个 pointer 事件
    只计算一次这个凸多边形，再交给所有笔迹复用；
  - 对每条笔迹的每一段线段，使用凸多边形半平面裁剪得到落在擦除区域内的参数区间；
    区间内的线段真正消失，区间外保留，并在边界处补出交点（压力 / 时间线性插值）；
  - 因此擦出的断口直接由黑板擦轮廓边界决定，**不会**因为原笔迹的采样点稀疏而
    在图标外面多擦一截；原采样点全部被覆盖时整条笔迹消失；
  - 剩余连续部分生成多条新笔迹（保留原来的 layer / brush / startTimeMs，
    重算 bbox，id 由调用方重新分配）；单点笔迹按该点是否在轮廓内决定去留。
- **线擦** `Eraser::lineHitsStroke`：
  - 鼠标热点（系统箭头的尖端）沿指针路径移动；路径只要触碰到笔迹可见墨迹的
    任意一段（或单点笔迹的那个点），就返回命中；
  - 可见墨迹的容差 = 当前屏幕上半个笔宽，即 `brush.width * transform.scale() / 2`；
    因此放大后笔迹变粗，命中范围也随之变粗，但不会额外扩大；
  - 线擦不使用橡皮的“粗细”滑条，`Eraser::lineHitsStroke` 也不再接收橡皮宽度参数；
  - 判定的是连接采样点的线段，而不是只检查采样点，所以快一点的拖动也不会漏掉；
  - 命中后整条笔迹删除。

命中宽度的视觉反馈：

- 面积擦的鼠标指针直接渲染 `src/qt/assets/eraser.svg`（ICC-CE 黑板擦资源），
  由 `src/app/resources.qrc` 嵌入可执行文件，再用 `QSvgRenderer` 画到鼠标位置；
  目标的宽高和圆角与 `Eraser::areaSweepPolygon` 的外轮廓一致；
- 线擦使用普通系统鼠标箭头，命中点就是箭头尖端，不再绘制圆形轮廓；
- 只有面积擦隐藏系统箭头，由 `CanvasWidget::drawEraserPreview()` 在
  鼠标悬停位置绘制黑板擦；因此黑板擦预览与面积擦形状一致；
- 线擦模式下，橡皮选项里的“粗细”滑条和加减按钮会置灰，因为它只控制面积擦；
- 触屏没有悬停预览，只有单指 / 双指操作本身。

## 撤销 / 重做

`core/Command` 定义命令接口，所有命令只存**差量**，不保存整份文档快照：

- `DocumentPatchCommand` 的基本操作是在文档某个 index 处，把 `before` 笔迹列表
  替换成 `after` 笔迹列表；
- `Document::replaceRange(index, removeCount, replacement)` 完成真正的文档修改
  并重建 id → index 表；
- 画笔 = 在末尾插入 1 条；线擦 = 删除 1 条；面积擦 = 替换成 0..N 条断笔；
  清空 = 在 index 0 删除所有笔迹（`before` 保存被清空笔迹，作为清空操作的差量）；
- 每次命令执行 / 撤销都会把 `before` 和 `after` 笔迹覆盖到的 tile 标脏，
  因此 tile 缓存不存过时像素。

画面顺序与多笔操作：

- 面积擦 / 线擦的一次指针步骤会从后往前收集受影响笔迹的 index，保证同时修改
  多条笔迹时后面的 index 不会因为前面的插入 / 删除而漂移；
- `DocumentPatchCommand::redo()` 按记录顺序执行，`undo()` 按逆序执行；
- 断笔会分配新的单调递增 id，撤销时恢复原 id，重做时恢复断笔的 id；
  新旧 id 生命周期不会冲突。

一次橡皮拖拽的合并：

- `UndoStack` 支持 `beginMacro()` / `endMacro()`；宏内每条小命令会**立即**
  应用到文档（所以擦除是实时的），但只暂存在宏中；
- 抬笔时 `endMacro()` 把这些小命令包成一个 `CompositeCommand` 压入撤销栈，
  因此一次拖拽只占一个撤销步骤；
- 宏为空（没擦到任何东西）时不产生历史项，也不清空可重做分支；
- 执行新命令会清掉 redo 分支；宏打开期间拒绝 undo / redo。

`clearDocument()`、`undo()`、`redo()` 都是控制器 API；浮动工具栏直接复用它们。
多页时每一页各自持有一份撤销栈，工具栏按钮只反映当前页的状态。

## 变换与视口

`core/Transform2D` 定义内容坐标到屏幕逻辑坐标的唯一公式：

```text
screen = rotation(angle) * (content * scale) + translation
```

- 平移只改 `translation`；
- 以屏幕锚点缩放 / 旋转时调整 `translation`，保证锚点下面的内容点不动；
- 缩放限制在 0.1x – 8x，旋转使用屏幕坐标习惯（y 向下，正角度为顺时针）；
- 内容坐标永远不包含屏幕像素信息。`core/Viewport` 负责屏幕尺寸、正反变换
  和可见内容包围盒。

`CanvasWidget` 里的所有屏幕坐标都是相对画布左上角的逻辑坐标；Qt 的
`devicePixelRatio` 只在构造 tile 位图时参与计算。每个页面的视口独立，切换页面
不会改变其它页面的视口。

## tile 缓存

tile 大小是 256（`core::kTileSize`）：

- tile 坐标 = `floor(内容坐标 / 256)`；
- 笔画提交后，按 `stroke.bbox` 把覆盖到的 tile 标脏，并登记该 tile；
- 渲染时只遍历视口可见的 tile；没有登记的 tile 直接跳过；
- 脏 tile 才重建：在 `QtCanvasRenderer` 中新建透明位图 →
  通过 `Document::strokesIntersecting(tileBounds)` 找相交笔画 →
  把内容坐标平移到 tile 局部 → 裁剪后画入位图 → 缓存 QPixmap 并绘制；
- 活跃笔迹永远走矢量重绘，不进入 tile 缓存；
- `TileCache` 只保存脏状态和 tile 坐标，不持有像素数据；QPixmap 由
  `QtCanvasRenderer` 持有。核心层的 tile 逻辑因此保持 Qt 无关。

缩放和缓存清晰度：

- tile 位图的渲染密度 = 当前缩放 × 屏幕 `devicePixelRatio`，上限 6 像素 / 内容单位；
- 滚轮缩放会直接让旧 tile 全部标脏，下一帧按新密度重建；
- 双指缩放时先切换成 `ICanvasRenderer::drawStroke` 的矢量回退，避免在手势中
  反复重建；手势结束后再重建 tile 位图；
- 旋转时继续使用已有 tile 位图，由 Qt 做带平滑采样的旋转；首版优先保证正确，
  极端角度下允许轻微变软；
- 目前不做 LRU 淘汰。以后要在 `TileCache` 增加 tile 移除接口，并让渲染器
  同步释放 QPixmap；调用方无需改变。

当前重建一个 tile 时会用简单 bbox 遍历找相交笔画（对单个 tile 调用
`Document::strokesIntersecting`）。这是 `SpatialIndex` 的占位实现，
接口留在 `Document` 上，后续可以替换成 tile 列表或网格索引而不影响渲染流程。

## 平移惯性

- `VelocityTracker` 用最近约 100ms 的双指中点采样估算屏幕速度；
  松手前停顿超过约 90ms 就视为速度 0。
- `Inertia` 使用指数阻尼：`v(t) = v0 * exp(-damping * t)`，位移按解析积分计算，
  不同帧率下滑行距离一致。默认 `damping = 4.5 / s`、初速度阈值 60 px/s、
  停止阈值 15 px/s、最高速度 8000 px/s。
- 惯性只作用于平移；缩放和旋转松手后立即停止。
- 如果双指手势被判定为近竖直（±10°），惯性速度的横向分量会被清零，
  只继续上下滑动。
- 阻尼可通过 `Inertia::setDamping()` 或 `CanvasController::setInertiaDamping()` 调整，
  后续设置面板可以直接复用。

## i18n 与 SECTL

- UI 文本通过 `i18n::Key` 获取，中文和英文两列成对维护；Qt 层使用
  `qt/QtI18n.h` 统一转换。当前语言由 `i18n::currentLanguage()` 保存，默认中文。
- 设置窗口的语言下拉框调用 `i18n::setLanguage()`；`AppController::setLanguage()`
  随后刷新工具栏、画布提示、托盘菜单和设置窗口文本。选项控件提供
  `retranslateUi()` 更新标签、checkbox 和 tooltip；页面数字通过格式化 key 生成。
- 阶段 4 新增了调整工具、语言设置和相关 tooltip 的中英文文本；阶段 5 新增了
  工具面板、文件资源管理器 / U 盘提示、打开白板和设置文本，并让工具面板在语言
  切换时即时重译。
- SECTL / 云同步不在今天范围内。将来若接入，应作为 UI / 装配层之外的可选模块，
  不得写进 `core`。

## 测试与已知取舍

`tests/core_tests.cpp` 是纯 C++ 测试，覆盖：`Transform2D` 锚点不变性、
`ActiveStroke` 分块与压平、`VelocityTracker`、`Inertia`、tile 坐标与脏状态、
双指手势、双指近竖直锁定的角度边界与惯性方向、控制器单指绘制、惯性停止、
双指缩放时的 tile 失效、双指松手惯性、第二根手指落下时保留已写笔迹，
触屏帧批处理后的纯平移不误触发 tile 回退，以及阶段 2 新增的：
面积擦线段裁剪 / 稀疏采样点断笔 / 圆角轮廓 / 扫过区域 / 变换后命中、
线擦的指针尖端 / 可见笔宽容差 / 线段命中与整笔删除、线擦不受橡皮粗细影响、
`Document::replaceRange` 的顺序保持、命令宏与 redo 分支清理、
撤销 / 重做画笔、面积擦、线擦、清空后的完整状态恢复。
阶段 4 新增了调整工具的单指 / 触摸平移、平移不产生笔迹，以及多指书写模式下
两个触点各自产生笔迹、不触发双指平移的检查。

阶段 4 的 UI 集成（透明覆盖层的窗口 alpha / 穿透、点笔和点鼠标的状态切换、
`WindowFromPoint` 命中测试、调整工具鼠标拖动、语言切换即时刷新、工具栏简化后的
尺寸）通过临时的 Qt 探针程序在真实 Windows 桌面上验证过；这个探针依赖真实 Qt
桌面平台，不属于持久化测试套件。持久化测试仍然只有不依赖 Qt 的
`lc_core_tests`。

阶段 5 用临时 Qt 探针验证了工具面板的开关、按钮顺序和竖向分隔、占位按钮、
打开设置、打开白板、桌面指针模式下的工具面板、文件资源管理器按钮提示和图标，
以及语言切换后的工具面板重译。后续布局修正另用临时探针验证了：
模式切换 / 翻页窗口是独立顶层窗口、位于左右下角、不会和批注栏重叠、工具面板
开关不影响它们、桌面模式隐藏、点 `打开白板` 后恢复，并检查了软件 logo 放大、
工具图标恢复 22 像素和工具栏宽度变化时的锚点。托盘图标的问题通过 Windows API
单独定位：当 exe
位于 `Low Mandatory Level` 时 `Shell_NotifyIcon` 返回访问被拒绝；把同一个 exe
放到普通目录以 Medium 完整性运行时，`Shell_NotifyIconGetRect` 返回有效矩形，
证明图标注册成功。探针和临时验证程序均未加入持久化测试。

已知取舍：

- 白板窗口和浮动工具栏都使用 `Qt::Tool` + `WindowStaysOnTopHint`；白板模式使用
  主屏幕的工作区几何，桌面模式使用全屏透明覆盖层，因此白板模式保留任务栏和托盘；
- 工具栏的“白板模式默认贴近底部、桌面模式上移一个任务栏高度”按工作区计算；
- 桌面覆盖层为了命中测试在透明模式填入了 1/255 的黑色 alpha；肉眼不可见，
  但这意味着覆盖层不是严格意义的“全透明”。如果以后要完全 alpha=0 且仍能
  在空白处落笔，需要改用不依赖像素命中测试的输入方案；
- 覆盖层全屏使用主屏幕，暂不支持多屏；鼠标穿透使用 Windows 的
  `WS_EX_TRANSPARENT`，在其它平台的 fallback 目前不做穿透；
- 笔的颜色和不透明度、宽度范围（及 7 个预设色）是阶段 3 的实现选择；
  `透明` 标签采用“值越大越不透明”的语义，并在工具提示中说明；
- 笔宽度是内容坐标，面积擦宽度是屏幕逻辑像素，两者单位不同；
- 笔调色盘使用非原生的 `QColorDialog` 并强制置顶，以避免被白板窗口挡住；
  它不修改透明度；
- 设置面板目前只有语言切换，语言不持久化；页面删除入口未加入（规格没有要求）；
- 工具面板里除 `文件资源管理器`、`打开设置` 外的工具按钮，以及套索选、
  数学绘图、打开文件、隐藏目前是占位按钮；
- 没有 U 盘时无法在本机验证可移动盘分支；当前按 `DRIVE_REMOVABLE` 识别，插上
  U 盘后应刷新图标并打开第一个可移动盘；
- 托盘图标除了可能被 Windows 11 收进溢出区，还会被 UIPI 拒绝低完整性进程的
  `Shell_NotifyIcon` 调用；工作区若继承了 Low 完整性标签，需要管理员修复标签
  或从普通目录运行 exe；
- 面积擦足迹的宽高比固定为所提供黑板擦图片的 38:56；“粗细”控制宽度，高度按比例推导。
  如果以后更换图片比例或需要独立控制宽高，需要同时改资源和
  `kAreaEraserHeightOverWidth`；
- 面积擦的圆角按 SVG 外轮廓（4.5 / 38 的宽度）近似，并用 4 段折线模拟每个圆角；
  更换图标或需要更精确的轮廓时需要同步调整常量 / 采样段数；
- 面积擦宽度按屏幕像素计算，放大时黑板擦本身不会变大；线擦的命中范围由笔迹自身的
  屏幕笔宽决定（半个笔宽），没有独立的线擦命中半径；触屏橡皮没有悬停预览；
- 撤销历史没有数量上限，也不做 LRU 淘汰；当前每个笔迹命令会复制受影响笔迹的数据，
  对课堂 Demo 的规模足够；
- 缩放 / 旋转的惯性不做；
- 竖直锁定只使用手势起始阶段的 8 像素位移判定一次，之后锁定到本次手势结束；
  不做水平锁定；调整工具不做竖直锁定；
- 没有 tile LRU 淘汰；极端大量笔迹时单个 tile 的重建会遍历所有已完成笔迹的 bbox；
- 旋转后的缓存位图使用平滑采样，极端角度下会出现轻微软化；
- 最大缩放 8x、tile 位图分辨率上限 6 像素 / 内容单位，是为了控制内存。

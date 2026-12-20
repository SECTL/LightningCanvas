# 架构说明（阶段 3）

LightningCanvas 是一个二维无限画布的课堂批注 Demo。阶段 2 已经打通：
事件输入 → 纯 C++ 控制器 → 笔迹 / 视口 / tile 缓存 → Qt 渲染器；阶段 3 在它上面
加入了正式的应用外壳：底部浮动工具栏、工具选项、模式滑块、多页、桌面模式 UI
预览和托盘。

阶段 4 才会接入真正的桌面透明覆盖层、鼠标穿透、调整工具和多指书写。阶段 3
的桌面模式目前只改变窗口状态和工具栏形态。

## 分层与依赖

```text
app/         组装：QApplication + AppController，AppController 持有两个 Qt 窗口
  └── qt/    Qt Widgets：AppController、WhiteboardWindow、FloatingToolbar、
             CanvasWidget、选项控件、QtCanvasRenderer（tile 位图）
        ├── render/     ICanvasRenderer 纯 C++ 渲染接口
        ├── platform/   平台/输入抽象接口（透明覆盖层与穿透在阶段 4 接入）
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

## 应用外壳（阶段 3）

`main.cpp` 创建 `QApplication`，设置 `quitOnLastWindowClosed(false)`，创建
`AppController` 并调用 `start()`。关闭任意窗口只会隐藏窗口或保持应用在托盘，
真正退出只能通过托盘的“退出”。

### Global 状态与装配

`AppController` 是唯一的应用级状态所有者：

- `WorkspaceMode`：`Whiteboard`、`DesktopPointer`、`DesktopAnnotating`；
- 当前工具（笔 / 面积擦 / 线擦）；
- 笔颜色、笔不透明度、笔粗细；
- 面积擦宽度（线擦不使用宽度）；
- 单页 / 多页模式；
- `WhiteboardWindow` 和 `FloatingToolbar`。

`FloatingToolbar` 不直接操作核心对象，而是通过 `std::function` 回调把用户操作
通知给 `AppController`：

- 工具切换、颜色、透明度、粗细；
- 橡皮宽度、橡皮模式 checkbox、清空；
- 模式滑块、上一页 / 下一页 / 选择页面；
- 鼠标 / 笔 / 退出白板；
- 软件图标拖动由工具栏自己处理，不需要回传。

`AppController` 收到状态变化后，通过

- `applySettingsToAllPages()`：把当前工具、笔刷和橡皮宽度同步到所有页面；
- `refreshToolbar()`：同步工具栏按钮、选项和页面文字；
- `handleCurrentCanvasStateChanged()`：更新清空 / 撤销 / 重做的启用状态；
- `handlePageChanged()`：在新建 / 切换页面后刷新工具栏。

### 白板窗口与多页

`WhiteboardWindow` 是独立的顶层 `QWidget`：

- 窗口标志：`Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint`；
- 几何位置：主屏幕的 `availableGeometry()`，因此给任务栏留出空间；它不出现在
  任务栏中；
- 每一页是一个页面容器，里面放一个 `CanvasWidget`。每个 `CanvasWidget` 持有
  自己的核心控制器、文档、撤销栈、视口和 tile 渲染状态；
- 初始只有一页；`addPage()` 创建新页面，`selectPage()` 切换当前页；
- 当前页变化时通知 `AppController`，由后者更新页面文字、工具按钮和选项；
- `CanvasWidget` 增加 `brush()` / `setBrush()` 门面，供 `AppController` 统一
  设置所有页面的笔刷；橡皮宽度也通过其控制器设置。

多页的实现放在 Qt 层，因为每一页对应一个独立的画布控件和渲染器；核心层仍保持
单文档语义，不引入页面列表。

### 浮动工具栏

`FloatingToolbar` 是主窗口：

- 窗口标志：`Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint`；
- `WA_TranslucentBackground` + `WA_ShowWithoutActivating`，用于圆角卡片和启动时
  不抢走白板焦点；
- 下半部分是一排 `QToolButton`，包含：软件图标（拖动把手）、鼠标、套索选、调整、
  笔、面积擦、线擦、清空、撤销、重做、数学绘图、打开文件、工具、退出白板、隐藏；
- 上半部分由当前工具决定：
  - 笔：`PenOptionsWidget`（7 色 + 调色盘、透明滑条、粗细滑条）；
  - 面积擦 / 线擦：`EraserOptionsWidget`（粗细、面积擦 / 线擦 checkbox、清空）；
- 白板模式下额外显示模式滑块；多页模式下显示
  `← 1/2 页面 →` 页面行；
- 桌面指针模式下上半部分全部隐藏，下半部分只显示软件图标、鼠标、笔、工具、隐藏；
- 桌面批注模式下上半部分恢复，下半部分恢复完整工具条，但隐藏“退出白板”；
- 工具栏所有按钮和复选框都设 `Qt::NoFocus`，鼠标点击后尽量把键盘焦点留在画布上，
  画布的 `Ctrl+Z` / `Ctrl+Y` 快捷键继续有效；
- 拖动：在软件图标上安装事件过滤器，记录按下时的全局坐标，移动时对顶层工具栏调用
  `move()`；因此拖动的是整个浮动窗口，而不只是图标。

工具栏位置：

- 白板模式：工作区底部上方 10 个逻辑像素；
- 桌面模式：再向上让出一个底部任务栏的高度（通过
  `screen->geometry().bottom() - screen->availableGeometry().bottom()` 计算）；
- 窗口宽度变化（例如出现页面行）时仍保持水平居中，并夹在工作区范围内。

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

### 桌面模式 UI 预览

`WorkspaceMode` 的语义在阶段 3 如下：

- `Whiteboard`：显示白板和完整工具栏，位置靠近工作区底部；
- `DesktopPointer`：隐藏白板，显示简化工具栏并上移；
- `DesktopAnnotating`：显示白板和完整工具栏，点“鼠标”回到
  `DesktopPointer`，但当前白板仍然是不透明的，鼠标不会穿透。

阶段 3 不做真正的 Windows 透明覆盖层和鼠标穿透；`DesktopPointer` /
`DesktopAnnotating` 只是 UI 状态与窗口显隐的预览。托盘菜单“白板模式”可以把
任意桌面预览状态切回 `Whiteboard`。阶段 4 会用平台能力替换这里的实现，同时保留
工具栏的这些状态和按钮约定。

### 托盘、设置和窗口层级

- `AppController` 创建 `QSystemTrayIcon`（图标为 `appIcon()`），它是
  `AppController` 的子对象；在 Windows 上可用时调用 `show()`；
- 托盘菜单是 `QMenu`，包含：显示 / 隐藏主窗口、白板模式、设置、退出；
- “显示 / 隐藏主窗口”切换的是浮动工具栏（主窗口）的显隐，不关闭白板；
- 设置窗口是亲子浮动工具栏的简易 `QDialog`，只有占位说明和关闭按钮；
  它设置了 `Qt::WindowStaysOnTopHint`，以便显示在当前置顶的白板之上；
- 页面选择菜单、托盘菜单和颜色对话框也都设置 `WindowStaysOnTopHint`；
- 两个主窗口都是 `Qt::Tool`，所以任务栏只保留托盘图标；白板使用工作区而不是
  物理屏幕，因此任务栏和托盘在白板模式下也保持可见；
- 白板和工具栏都是置顶窗口。Windows 在点击白板时会把白板抬到同一置顶层里的
  工具栏上面；`AppController` 在 `QApplication` 上安装事件过滤器，在白板被激活、
  白板内发生鼠标按下 / 双击、触摸开始、手写笔按下或滚轮事件时，都会重新调用
  `toolbar_->raise()`，让工具栏始终浮在白板上方。事件过滤器只检查事件目标是否
  位于白板窗口内，不会拦截或消费事件本身；
- 真正的顶层穿透 / 覆盖层策略属于阶段 4，不在这里提前实现。

Windows 11 可能把新注册的托盘图标放进任务栏的溢出区（`^`），这是系统行为；
程序里的 `QSystemTrayIcon` 对象仍然存在且可用。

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

阶段 3 的模式滑块只改变页面 UI（单页 / 多页），不改变控制器的手势策略：两种
模式下双指仍然是平移 + 缩放 + 旋转。多指同时书写属于阶段 4。

笔工具双指平移的竖直锁定由 `TwoFingerGesture::PanConstraint` 控制：

- 控制器目前给笔 / 橡皮工具传入 `SnapVerticalWithin10Degrees`；
  以后“调整工具”应传 `PanConstraint::Free`，只有笔工具下的双指滑动启用锁定。
- 累计位移达到 8 个逻辑像素后判定一次方向；若与竖直线夹角 ≤ 10°
  （向上、向下都算），本次手势余下时间的平移只保留竖直分量。
- 未满 8 像素的位移先暂存，判定时一次性补上；这样不会因为触控抖动在开头丢方向。
- 判定为竖直后，本次手势不因后续手指倾斜而解锁；如果一开始超过 10°，
  本次手势保持自由二维平移。
- 判定为竖直时，`TwoFingerGesture::end()` 会把松手速度的横向分量清零，
  因此接上的惯性也只沿竖直方向滑动。

平台能力（Windows 透明覆盖层、鼠标穿透、托盘外面的系统级窗口层级等）尚未接入，
将在阶段 4 通过 `platform/` 的纯 C++ 接口和 Win32 实现接入，不进入核心层和 UI
状态机。阶段 3 只使用 Qt 的窗口标志完成托盘窗口 / 置顶 / 工作区定位。

## 橡皮（面积擦 / 线擦）

`core/Tool.h` 定义当前单指针工具：`Pen`、`EraserArea`、`EraserLine`。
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

`clearDocument()`、`undo()`、`redo()` 都是控制器 API；阶段 3 的浮动工具栏直接
复用它们。多页时每一页各自持有一份撤销栈，工具栏按钮只反映当前页的状态。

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
  `qt/QtI18n.h` 统一转换。当前默认中文，语言切换在阶段 4 接入。
- 阶段 3 新增了工具按钮、托盘菜单、设置窗口、模式滑块和页面导航的 key；
  两列同步维护。页面数据里的“第 N 页”由格式化函数生成。
- SECTL / 云同步不在今天范围内。将来若接入，应作为 UI / 装配层之外的可选模块，
  不得写进 `core`。

## 测试与阶段 3 的已知取舍

`tests/core_tests.cpp` 是纯 C++ 测试，覆盖：`Transform2D` 锚点不变性、
`ActiveStroke` 分块与压平、`VelocityTracker`、`Inertia`、tile 坐标与脏状态、
双指手势、双指近竖直锁定的角度边界与惯性方向、控制器单指绘制、惯性停止、
双指缩放时的 tile 失效、双指松手惯性、第二根手指落下时保留已写笔迹，
触屏帧批处理后的纯平移不误触发 tile 回退，以及阶段 2 新增的：
面积擦线段裁剪 / 稀疏采样点断笔 / 圆角轮廓 / 扫过区域 / 变换后命中、
线擦的指针尖端 / 可见笔宽容差 / 线段命中与整笔删除、线擦不受橡皮粗细影响、
`Document::replaceRange` 的顺序保持、命令宏与 redo 分支清理、
撤销 / 重做画笔、面积擦、线擦、清空后的完整状态恢复。

阶段 3 的 UI 集成（工具切换和选项同步、清空 / 历史状态、多页创建与页面选择、
桌面模式状态转换、托盘菜单回调、拖动、窗口标志、颜色 / 设置对话框的置顶）
通过临时的 Qt 探针程序验证过；这个探针依赖真实 Qt 桌面平台，不属于持久化
测试套件。持久化测试仍然只有不依赖 Qt 的 `lc_core_tests`。

已知取舍：

- 白板窗口和浮动工具栏目前都使用 `Qt::Tool` + `WindowStaysOnTopHint`，白板
  使用主屏幕的工作区几何，因此白板模式也保留任务栏和托盘；阶段 4 的透明覆盖层
  会重新定义桌面模式下的窗口层级和穿透，但白板模式仍需要保留托盘入口；
- 工具栏的“白板模式默认贴近底部、桌面模式上移一个任务栏高度”按工作区计算；
  这与阶段 4 覆盖层的真实位置不同，但保证了阶段 3 托盘可用；
- 笔的颜色和不透明度、宽度范围（及 7 个预设色）是阶段 3 的实现选择；
  `透明` 标签采用“值越大越不透明”的语义，并在工具提示中说明；
- 笔宽度是内容坐标，面积擦宽度是屏幕逻辑像素，两者单位不同；
- 笔调色盘使用非原生的 `QColorDialog` 并强制置顶，以避免被白板窗口挡住；
  它不修改透明度；
- 桌面模式只是 UI 预览：白板在批注状态仍然不透明、鼠标不会穿透；透明覆盖层、
  多指书写和调整工具都属于阶段 4；
- 模式滑块只改变页面 UI 与页面导航，不改变当前的双指手势；多指同时书写尚未实现；
- 设置面板是占位说明，页面删除入口未加入（规格没有要求）；
- 套索选、调整、数学绘图、打开文件、工具、隐藏目前是占位按钮；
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
- 触屏双指同时书写尚未实现；目前第二根手指会先结束当前单指笔迹 / 橡皮拖拽，
  然后视为进入双指移动手势；
- 竖直锁定只使用手势起始阶段的 8 像素位移判定一次，之后锁定到本次手势结束；
  不做水平锁定；
- 没有 tile LRU 淘汰；极端大量笔迹时单个 tile 的重建会遍历所有已完成笔迹的 bbox；
- 旋转后的缓存位图使用平滑采样，极端角度下会出现轻微软化；
- 最大缩放 8x、tile 位图分辨率上限 6 像素 / 内容单位，是为了控制内存。

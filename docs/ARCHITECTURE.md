# 架构说明（阶段 1）

LightningCanvas 是一个二维无限画布的课堂批注 Demo。阶段 1 已经打通：
事件输入 → 纯 C++ 控制器 → 笔迹 / 视口 / tile 缓存 → Qt 渲染器。

阶段 1 的范围是白板画布、画笔、平移 / 缩放 / 旋转、平移惯性和 tile 缓存；
橡皮、撤销、完整工具栏、桌面覆盖层等按计划在后续阶段加入。

## 分层与依赖

```text
app/         组装：创建 QApplication 和主窗口
  └── qt/    Qt Widgets 窗口、CanvasWidget、QtCanvasRenderer（tile 位图）
        ├── render/     ICanvasRenderer 纯 C++ 渲染接口
        ├── platform/   未来的平台/穿透能力接口（阶段 4 使用）
        ├── i18n/       文本 key 表（纯 C++）
        └── core/       数据、笔迹、变换、手势、惯性、tile 状态（纯 C++）
```

编译期依赖规则：

- `render`、`platform` 依赖 `core`；
- `qt` 依赖 `core`、`render`、`platform`、`i18n` 和 Qt Widgets；
- `i18n` 独立；
- **`core/` 不依赖 Qt、不依赖 Win32 API，只使用 C++ 标准库。**
- **`render/` 的接口不包含 Qt 类型。** Qt 实现放在 `qt/`。

| CMake 目标 | 目录 | 是否链接 Qt |
| --- | --- | --- |
| `lc_core` | `src/core/` | 否 |
| `lc_render` | `src/render/` | 否（接口目标） |
| `lc_platform` | `src/platform/` | 否（接口目标） |
| `lc_i18n` | `src/i18n/` | 否 |
| `lc_qt` | `src/qt/` | 是，仅 `Qt6::Widgets` |
| `LightningCanvas` | `src/app/` | 通过 `lc_qt` 间接使用 |
| `lc_core_tests` | `tests/` | 否 |

`lc_core` 是普通静态库，拥有自己的编译单元且没有 Qt 的 include 路径。
因此 `core/` 里误写 `#include <QString>` 会在编译 `lc_core` 时直接失败。

## 输入与控制器

`core/PointerEvent.h` 是纯 C++ 的输入事件契约：

- `id`（pointerId）、`phase`（Down / Move / Up / Cancel）；
- 屏幕逻辑坐标、压力、`timeSeconds`、`kind`（Mouse / Touch / Pen）。

`qt/CanvasWidget` 是当前唯一的输入适配器：它把 Qt 鼠标事件翻译成
`PointerKind::Mouse`，把 `QTouchEvent` 翻译成 `PointerKind::Touch`
（Qt 的触控点 id 整体 +1，避免和鼠标使用的 0 冲突），再交给
`core::CanvasController`。控制器只认识这个纯 C++ 契约，所以可以在没有 Qt 的
核心测试里完整验证手势状态机。将来接入其它输入源时，只需要再写一个事件翻译器。

一次 `QTouchEvent` 里可能同时包含多根手指的位置变化。`CanvasWidget` 用
`beginTouchFrame()` / `endTouchFrame()` 包住这一帧的所有触控点，双指手势只按
这一帧的最终位置更新一次。否则两指同时移动会被拆成两次中间缩放 / 旋转，
纯平移也会误触发 tile 矢量回退。

阶段 1 的控制器规则：

- 单指 / 鼠标左键：`activeStrokes_[pointerId]` 开始一条活跃笔迹；
  移动追加点；抬起时 `finish()` 压平成 `Stroke`、加入 `Document`，并把包围盒
  覆盖到的 tile 标脏。活跃笔迹按 256 点一个 chunk 存储。
- 双指：第二根手指按下时先把当前尚未完成的单指笔迹 `finish()` 压平提交，
  **绝不取消**已写内容；然后才进入 `TwoFingerGesture`。
  中点位移 → 平移，两指距离变化 → 缩放，连线角度变化 → 旋转。
- 任意指针按下都会先停止正在进行的惯性。如果这一下恰好是在停止惯性，
  该指针被标记为“仅按住”，直到抬起前都不会落笔。
- 双指先后抬起时，先记住松手速度；只有最后一根手指离开且仍在很短的
  时间窗口内，才开始平移惯性。还有手指在屏幕上时不会滑动画布。
- 双指手势结束后，剩下的手指必须全部抬起，才会恢复单指书写，避免误画。
- 手势进行中的缩放会让 tile 位图分辨率过时：控制器切换到矢量回退，
  手势结束时统一 `invalidateAll()`，下一帧再按新分辨率重建位图。

笔工具双指平移的竖直锁定由 `TwoFingerGesture::PanConstraint` 控制：

- 控制器目前给笔工具传入 `SnapVerticalWithin10Degrees`；
  以后“调整工具”应传 `PanConstraint::Free`，只有笔工具下的双指滑动启用锁定。
- 累计位移达到 8 个逻辑像素后判定一次方向；若与竖直线夹角 ≤ 10°
  （向上、向下都算），本次手势余下时间的平移只保留竖直分量。
- 未满 8 像素的位移先暂存，判定时一次性补上；这样不会因为触控抖动在开头丢方向。
- 判定为竖直后，本次手势不因后续手指倾斜而解锁；如果一开始超过 10°，
  本次手势保持自由二维平移。
- 判定为竖直时，`TwoFingerGesture::end()` 会把松手速度的横向分量清零，
  因此接上的惯性也只沿竖直方向滑动。

平台能力（例如 Windows 透明覆盖层、鼠标穿透）不属于阶段 1，将在阶段 4
通过 `platform/` 的纯 C++ 接口和 Win32 实现接入，不进入核心层和 UI 状态机。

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
`devicePixelRatio` 只在构造 tile 位图时参与计算。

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
  阶段 3 的设置面板可以直接复用。

## i18n 与 SECTL

- UI 文本通过 `i18n::Key` 获取，中文和英文两列成对维护；Qt 层使用
  `qt/QtI18n.h` 统一转换。阶段 1 默认中文，语言切换在阶段 4 接入。
- SECTL / 云同步不在今天范围内。将来若接入，应作为 UI / 装配层之外的可选模块，
  不得写进 `core`。

## 测试与阶段 1 的已知取舍

`tests/core_tests.cpp` 是纯 C++ 测试，覆盖：`Transform2D` 锚点不变性、
`ActiveStroke` 分块与压平、`VelocityTracker`、`Inertia`、tile 坐标与脏状态、
双指手势、双指近竖直锁定的角度边界与惯性方向、控制器单指绘制、惯性停止、
双指缩放时的 tile 失效、双指松手惯性、第二根手指落下时保留已写笔迹，
以及触屏帧批处理后的纯平移不误触发 tile 回退。

已知取舍：

- 缩放 / 旋转的惯性不做；
- 触屏双指同时书写（阶段 4 的模式二）尚未实现；阶段 1 第二根手指会先提交当前
  单指笔迹，然后视为进入双指移动手势；
- 竖直锁定只使用手势起始阶段的 8 像素位移判定一次，之后锁定到本次手势结束；
  不做水平锁定；
- 没有 LRU 淘汰；极端大量笔迹时单个 tile 的重建会遍历所有已完成笔迹的 bbox；
- 旋转后的缓存位图使用平滑采样，极端角度下会出现轻微软化；
- 最大缩放 8x、tile 位图分辨率上限 6 像素 / 内容单位，是为了控制内存。

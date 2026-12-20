# 架构说明（阶段 0）

LightningCanvas 是一个二维无限画布的课堂批注 Demo。当前只搭了工程骨架和空窗口，
后续按阶段加入画布、笔迹、橡皮、撤销、tile 缓存、工具栏与桌面覆盖层。

## 分层与依赖

```text
app/         组装：创建 QApplication 和主窗口
  └── qt/    Qt Widgets 窗口、工具栏、Qt 渲染与输入适配
        ├── render/     渲染抽象接口（纯 C++）
        ├── platform/   平台/输入/穿透抽象接口（纯 C++，Windows 实现隔离在内部）
        ├── i18n/       文本 key 表（纯 C++）
        └── core/       数据、笔迹、变换、撤销、橡皮、tile 逻辑（纯 C++）
```

编译期依赖规则：

- `render`、`platform` 依赖 `core`；
- `qt` 依赖 `core`、`render`、`platform`、`i18n` 和 Qt Widgets；
- `i18n` 独立；
- **`core/` 不依赖 Qt、不依赖 Win32 API，只使用 C++ 标准库。**
- **`render/`、`platform/` 的接口不包含 Qt 类型。** 具体 Qt 实现放在 `qt/`，
  Windows 专用实现放在 `platform/win/`。

目标对应关系：

| CMake 目标 | 目录 | 是否链接 Qt |
| --- | --- | --- |
| `lc_core` | `src/core/` | 否 |
| `lc_render` | `src/render/` | 否（接口目标） |
| `lc_platform` | `src/platform/` | 否（接口目标） |
| `lc_i18n` | `src/i18n/` | 否 |
| `lc_qt` | `src/qt/` | 是，仅 `Qt6::Widgets` |
| `LightningCanvas` | `src/app/` | 通过 `lc_qt` 间接使用 |

`core` 是普通静态库，拥有自己的编译单元且没有 Qt 的 include 路径；
因此 `core/` 里误写 `#include <QString>` 会在编译 `lc_core` 时直接失败，
而不是悄悄依赖 Qt。

## 已确定的约定

- 全项目使用 C++20，统一采用“头文件 + `.cpp`”，不使用 C++20 modules。
- 数据模型和算法里的几何坐标都是**内容坐标**；渲染时由 `Transform2D`
  转成屏幕坐标。该类型在阶段 1 加入。
- UI 文本一律通过 `i18n::Key` 获取；中英文两列现在就成对维护。
  阶段 0 默认中文，语言切换在阶段 4 接入。
- SECTL / 云同步不在今天范围内。将来若接入，应作为 UI/装配层之外的
  可选模块，不得写进 `core`。
- 平台能力（例如 Windows 透明覆盖层的鼠标穿透）通过 `platform/` 的
  纯 C++ 接口暴露，Win32 细节不进入 UI 和核心层。

## 阶段 0 的边界

目前只实现：

- CMake 工程与各层目标；
- `core/Point.h` 基础点类型（后续阶段继续扩展）；
- `i18n` 的文本表机制；
- 一个可编译、可启动的 Qt Widgets 空窗口。

`IRenderer`、输入接口、平台接口等会在阶段 1 / 阶段 4 第一次被真正使用时再加入，
避免先写一堆无法验证的空接口。分层目录、CMake 目标和依赖方向已经就位。

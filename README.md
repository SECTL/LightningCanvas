# LightningCanvas

二维无限画布课堂批注软件 Demo：白板 + 桌面覆盖层，目标是让老师一次操作就能把
写好的内容移到合适位置。项目参加 AI 黑客松，当前处于**阶段 1：白板画布与
平移 / 缩放 / 旋转 / 惯性 / tile 缓存**。

> 以后会认真做的~现在只是为了参加黑客松做的一个 Demo~

## 当前进度（阶段 1）

- 白板画布可以书写：鼠标左键拖动或触屏单指书写；
- 活跃笔迹按 256 点一块存储，抬笔后压平成正式 `Stroke`（`vector<Point>`）；
- `Transform2D` / `Viewport` 支持平移、缩放（0.1x – 8x）和旋转；
- 双指触摸：平移 + 缩放 + 旋转；鼠标可用右键 / 中键拖动平移、滚轮缩放、
  Shift+滚轮旋转来测试同一套视口逻辑；
- 双指书写时第二根手指按下不会丢掉已写内容：当前笔迹先提交保留，再进入双指手势；
- 笔工具下的双指近竖直滑动（±10°）会锁定为竖直上下滑动，松手后的惯性也保持竖直；
- 平移惯性：双指松开或鼠标右键拖动松手后画布继续滑，阻尼参数可调；
  滑动中任意鼠标 / 触摸按下都会立即停止；
- tile 位图缓存：tile 大小 256，只绘制屏幕可见 tile，脏 tile 才重建；
  缩放过程中临时矢量重绘，手势结束后按新分辨率重建缓存；
- `core` 仍是纯 C++ 静态库，不链接也不包含 Qt；
- 核心层测试覆盖变换、分块笔迹、tile 数学、惯性、双指手势和控制器状态。

阶段 1 **还没有**：橡皮、面积擦 / 线擦、撤销重做、完整底部工具栏、托盘、
桌面透明覆盖层、模式滑块、多页、多指同时书写。这些按阶段计划在后续加入。

功能按阶段逐步加入；每阶段结束时需要验收，确认后再进入下一阶段。

## 环境要求

- Windows 10/11
- Qt 6.9.3（MinGW 64-bit）
- CMake 3.21 或更高
- MinGW-w64（推荐 Qt 安装器自带的 13.1.0）

本项目使用 C++20，模块统一采用“头文件 + `.cpp`”的形式。

## 构建与运行

### 方式一：Qt Creator

用 Qt Creator 打开根目录的 `CMakeLists.txt`，选择 Qt 6.9.3 MinGW 64-bit Kit，
然后 Build / Run。

### 方式二：VS Code + CMake Tools

先安装 **CMake Tools** 和 **C/C++** 扩展，然后用 VS Code 打开仓库根目录：

1. `Ctrl+Shift+P` → **CMake: Select Configure Preset** → 选择
   `Qt 6.9.3 + MinGW 13.1.0 (Debug)`；
2. `Ctrl+Shift+P` → **CMake: Configure**；
3. `Ctrl+Shift+P` → **CMake: Build**。

这些参数已经写在根目录的 `CMakePresets.json` 里；`.vscode/settings.json`
会让 C/C++ 扩展从 CMake Tools 读取 include 路径，避免误报找不到 Qt 头文件。
如果仍然有红色波浪线，执行 **C/C++: Reset IntelliSense Database** 并重新加载窗口。
`CMakePresets.json` 默认按本机 `C:\Qt` 路径填写，换机器时需要改里面的 Qt 和 MinGW 路径。

### 方式三：脚本（默认 Qt 安装路径为 `C:\Qt`）

```bat
scripts\build.cmd
scripts\run.cmd
```

如果 Qt 装在别的位置，先在命令行覆盖环境变量：

```bat
set "QT_DIR=D:\Qt\6.9.3\mingw_64"
set "MINGW_DIR=D:\Qt\Tools\mingw1310_64"
scripts\build.cmd
scripts\run.cmd
```

### 方式四：手动执行 CMake

在 PowerShell 中，从仓库根目录执行：

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.9.3\mingw_64\bin;$env:PATH"

cmake -S . -B build -G "MinGW Makefiles" `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.9.3/mingw_64 `
  -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe

cmake --build build
.\build\bin\LightningCanvas.exe
```

注意：MinGW 请使用 Qt 自带的 13.1.0，不要混用系统里其它版本的 GCC，
否则可能和 Qt 的 C++ 运行库不兼容。

运行核心测试（不依赖 Qt）：

```powershell
ctest --test-dir build --output-on-failure
```

测试默认随工程一起构建；配置时加 `-DLC_BUILD_TESTS=OFF` 可以关闭。

## 阶段 1 操作方式

首次落笔前画布左上角会显示操作提示，开始书写后提示自动收起。

| 输入 | 行为 |
| --- | --- |
| 鼠标左键拖动 / 触屏单指 | 书写 |
| 鼠标右键或中键拖动 | 平移；松手后按松手速度继续惯性滑动 |
| 触屏双指 | 平移 + 缩放 + 旋转；双指松开后继续平移惯性 |
| 滚轮 | 以鼠标位置为锚点缩放 |
| Shift + 滚轮 | 以鼠标位置为锚点旋转 |
| 滚动中任意鼠标按下 / 手指按下 | 立即停止惯性；这一下只负责“按住”，不会落笔 |
| `R` | 视角复位（平移归零、缩放 1x、旋转 0） |

阶段 1 的触屏规则：

- 单指书写，双指手势；
- 如果正在单指书写时第二根手指按下，会先把当前尚未完成的笔迹正常提交保留，
  然后才进入双指手势；已经写下的内容不会消失（袖子、手掌蹭到也不怕）；
- 双指手势结束后，剩下的手指要全部抬起，单指书写才会恢复。

惯性只作用于平移；缩放和旋转松手后不会继续变化。阻尼默认值为 4.5（1/秒），
可在 [src/core/Inertia.h](src/core/Inertia.h) 或通过
`CanvasController::setInertiaDamping()` 调整。

### 双指竖直锁定

- 双指平移先累计约 8 个逻辑像素的位移，再判断方向；
- 如果这次位移与竖直方向的夹角在 ±10° 以内（向上、向下都算），
  本次手势余下时间的平移只保留竖直分量，横向漂移会被忽略；
- 松手后的惯性也只沿竖直方向继续；
- 如果一开始的方向超过 10°，则保持正常的自由二维平移；
- 这个锁定按“单次手势”生效：判定为竖直后，本次手势后续不会因为手指略有倾斜就解锁；
- 鼠标右键 / 中键拖动仍然是自由平移，不做竖直锁定。

代码里通过 `TwoFingerGesture::PanConstraint` 区分策略：阶段 1 的笔工具使用
`SnapVerticalWithin10Degrees`；以后加入“调整工具”时，调整工具应使用
`PanConstraint::Free`，这样竖直锁定只保留给笔工具下的双指滑动。

## 阶段 1 验收

1. 按上面的任一方式构建成功。
2. 鼠标左键在白板上画几笔（可以跨过 256 像素的 tile 边界），笔迹连续、不闪烁。
3. 右键 / 中键拖动平移画布，快速松手后画布继续滑动；滑动中按一下鼠标左键或
   触摸屏幕，画布立即停住，并且这次按下不会留下墨点；再次按下并拖动可以正常书写。
4. 滚轮缩放、Shift+滚轮旋转、`R` 复位视角；放大或旋转后笔迹仍然正确，
   缩放结束后 tile 缓存重新建立。
5. 触屏单指写一段，不抬笔，再用第二根手指碰一下屏幕：刚才写下的内容必须保留为
   一笔完整笔迹，不能消失，然后才进入双指手势。
6. 触屏双指稍微斜着向上 / 向下滑（左右漂移不超过 10°）：画布只上下移动，
   看不到横向漂移；松手后的惯性也只上下滑。故意斜着滑超过 10° 时，应该恢复自由二维平移。
7. 触屏单指书写，双指平移 / 缩放 / 旋转，双指快速松开产生惯性，触摸立即停住；
   双指手势结束后剩下的单根手指不会误画。
8. `ctest --test-dir build --output-on-failure` 通过。

## 架构

详见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)。

```text
src/
  core/       纯 C++：点/笔迹、活跃笔迹、变换、视口、控制器、惯性、tile 缓存
  render/     纯 C++ 渲染接口 ICanvasRenderer
  platform/   纯 C++ 平台/输入抽象接口，Windows 细节隔离
  qt/         Qt Widgets 窗口、画布控件、Qt 位图渲染器
  app/        main.cpp，装配
  i18n/       文本 key 表
```

仓库里的 `dsh/` 是界面参考截图（ICCCE），已加入 `.gitignore`，不会提交。

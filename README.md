# LightningCanvas

二维无限画布课堂批注软件 Demo：白板 + 桌面覆盖层，目标是让老师一次操作就能把
写好的内容移到合适位置。项目参加 AI 黑客松，当前处于**阶段 0：工程骨架**。

> 以后会认真做的~现在只是为了参加黑客松做的一个 Demo~

## 当前进度（阶段 0）

- CMake + Qt 6.9.3 Widgets + MinGW-w64 工程可编译；
- `core / render / platform / qt / app / i18n` 六层目录和 CMake 目标已就位；
- `core` 是纯 C++ 静态库，不链接也不包含 Qt；
- 空窗口可以启动；
- UI 文本已经走 i18n key（当前示例为中英文两列，默认中文）。

功能按阶段逐步加入，阶段之间需要验收，详细计划见任务说明。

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

## 阶段 0 验收

1. 按上面的任一方式构建成功。
2. 启动后出现一个标题为 `LightningCanvas 批注白板` 的空窗口，关闭即退出。
3. `src/core/` 下没有 Qt 头文件；`lc_core` 目标也不链接 Qt。

## 架构

详见 [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)。

```text
src/
  core/       纯 C++：点、笔迹、变换、撤销、橡皮、tile 逻辑（后续阶段加入）
  render/     纯 C++ 渲染抽象接口
  platform/   纯 C++ 平台/输入抽象接口，Windows 细节隔离
  qt/         Qt Widgets 窗口与适配
  app/        main.cpp，装配
  i18n/       文本 key 表
```

仓库里的 `dsh/` 是界面参考截图（ICCCE），已加入 `.gitignore`，不会提交。

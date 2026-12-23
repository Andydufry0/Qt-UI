# Vision-Ai

Qt5 工业视觉软件常用控件的可复用实现：**图像显示**、**日志面板**、**参数配置**。附带一个示例程序，编译后即可验证三个控件的行为。

只依赖 Qt5（Core / Gui / Widgets），无第三方库。

## 控件一览

| 控件 | 头文件 | 能力 |
|---|---|---|
| `ImageDisplayWidget` | `widgets/imagedisplaywidget.h` | 基于 `QGraphicsView`；滚轮以鼠标位置为中心缩放、左键拖拽平移、双击等比例适配；放大用最近邻（像素锐利）、缩小用平滑（抗混叠）；`setImage` / `fitView` / `resetView` 三个接口；空图不崩溃 |
| `LogWidget` | `widgets/logwidget.h` | 自动接管 `qDebug` / `qWarning` / `qCritical`；四级着色 + 等级过滤下拉框；5000 行内存上限（自动丢最旧）；按天落盘 `logs/log_yyyyMMdd.log`（文件记全量、不受界面过滤影响）；「本地保存」开关、导出 `.log`、清空、自动滚动；`appendLog` 跨线程安全（队列信号） |
| `AppConfig` | `widgets/appconfig.h` | 静态接口单例（无需持有实例指针）；`QSettings` 持久化到 exe 同目录 `config.ini`；任意 `QVariant` 键值对，新参数接入零改动；`set` 后自动延迟写盘，`sync()` 强制立即落盘 |

## 目录结构

```
Vision-Ai/
├─ Vision-Ai.pro          示例程序工程（qmake）
├─ widgets.pri            控件源码清单，其他工程 include 即可复用
├─ widgets/               控件实现
│  ├─ appconfig.h/.cpp
│  ├─ imagedisplaywidget.h/.cpp
│  └─ logwidget.h/.cpp
├─ demo/                  示例程序
│  ├─ main.cpp
│  ├─ mainwindow.h/.cpp
│  └─ mainwindow.ui
└─ build/                 构建输出（不入库）
```

## 编译运行

Qt Creator：打开 `Vision-Ai.pro`，选择套件（Qt5 + MSVC 或 MinGW），构建运行。

命令行（MSVC + Qt5.14.2 示例）：

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat"
mkdir build\verify && cd build\verify
C:\Qt\Qt5.14.2\5.14.2\msvc2017_64\bin\qmake.exe ..\..\Vision-Ai.pro
nmake release
```

生成的可执行文件首次运行会在同目录创建 `config.ini`，日志写入 `logs/`。

## 在其他工程里复用

在 `.pro` 里加一行即可，不需要拷贝源码：

```qmake
include(E:/rrd/program/Vision-Ai/widgets.pri)
```

然后正常 `#include "imagedisplaywidget.h"`、`#include "logwidget.h"`、`#include "appconfig.h"`。

## 配置文件

`config.ini` 位于可执行文件同目录（随程序便携部署，不写注册表）。示例程序用到的键：

| 键 | 类型 | 含义 |
|---|---|---|
| `ui/geometry` | `QByteArray` | 主窗口几何（位置、大小、最大化状态） |
| `ui/splitter` | `QByteArray` | 上下分割条比例 |
| `log/minLevel` | `int` | 界面日志过滤等级（0 Debug / 1 Info / 2 Warning / 3 Error） |
| `log/autoScroll` | `bool` | 新日志是否自动滚动到底部 |
| `log/saveToFile` | `bool` | 是否写本地日志文件（默认开启） |

## 已知边界

- **能用**：作为普通 Qt Widget 嵌入任意 `QMainWindow` / 布局；图像为 `QImage` 内存位图，常见格式（png/jpg/bmp/tif）都支持。
- **有条件可用**：`LogWidget` 的落盘在 UI 线程执行，日志量极大（每秒数千条）时建议先做批量聚合；`ImageDisplayWidget` 面向单帧显示，不做视频流式刷新。
- **不能用**：`ImageDisplayWidget` 不是图像处理库，不提供放大镜、ROI 标注、像素取值等测量功能；本项目也不做图像算法，只做显示与交互。

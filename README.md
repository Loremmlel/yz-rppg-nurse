# rPPG 护士站桌面端（Qt6/C++20）

本项目是护士站监控客户端，负责连接后端 REST + WebSocket 服务，实时展示病区床位生命体征与告警信息，并提供服务器地址配置能力。

## 1. 项目功能

- **病区监控主页**：按病区查看房间/床位卡片，显示患者与实时指标（HR/SQI）。
- **实时数据融合**：采用“REST 静态基线 + WS 实时覆盖”方式更新床位显示。
- **告警中心**：接收 `alarm.trigger`/`alarm.resolve`，聚合并去重后展示活跃告警。
- **断线重连与订阅恢复**：WebSocket 自动退避重连，连接恢复后自动恢复病区订阅。
- **网络配置管理**：设置页可修改服务器 Host/Port，保存到可执行文件同目录 `config.ini` 并立即生效。

## 2. 项目结构与文件用途

```text
nurse/
├─ CMakeLists.txt                   # 构建入口，Qt 组件依赖与 Windows 下 windeployqt
├─ AGENTS.md                        # 项目架构与协作约定
├─ resources/
│  ├─ resources.qrc                 # Qt 资源清单（QSS）
│  └─ styles/
│     ├─ global.qss                 # 全局样式
│     ├─ main_window.qss            # 主窗口样式
│     ├─ home.qss                   # 主页样式
│     └─ settings.qss               # 设置页样式
└─ src/
   ├─ main.cpp                      # QApplication 入口，加载样式并启动 AppController
   ├─ core/
   │  ├─ AppController.h/.cpp       # 应用编排层：连接 UI/Service、管理 WS 子线程生命周期
   ├─ service/
   │  ├─ ApiClient.h/.cpp           # REST 客户端（QNetworkAccessManager）
   │  ├─ WardService.h/.cpp         # 病区/病房 REST 业务封装
   │  ├─ WebSocketClient.h/.cpp     # WS 连接、重连、订阅/退订、消息收发
   │  └─ ConfigService.h/.cpp       # 配置读取/保存与广播（config.ini）
   ├─ ui/
   │  ├─ MainWindow.h/.cpp          # 顶部导航 + 页面容器（Home/Settings）
   │  ├─ pages/
   │  │  ├─ HomePage.h/.cpp         # 护士站主页：床位网格、告警面板、WS 消息分发
   │  │  ├─ AlarmStateStore.h/.cpp  # 告警聚合与去重
   │  │  └─ SettingsPage.h/.cpp     # 网络配置表单
   │  └─ widgets/
   │     ├─ BedCard.h/.cpp          # 床位卡片组件
   │     ├─ AlertCard.h/.cpp        # 告警卡片组件
   │     └─ RoomCard.h/.cpp         # 房间组件（当前主流程未使用）
   ├─ model/
   │  ├─ AppConfig.h                # 配置值对象（host/port/baseUrl）
   │  ├─ Ward.h / Room.h / Bed.h    # 业务模型 + fromJson 解析
   │  └─ Patient.h                  # 患者模型
   └─ util/
      ├─ StyleLoader.h              # QSS 资源加载工具
      └─ TimeFormatUtil.h           # 时间格式转换工具
```

## 3. C++ 环境准备（Windows，重点）

> 本项目当前使用 **Qt 6.9 + MinGW 13.1**。  
> 关键原则：**Qt 使用什么编译器，就用同一编译器构建 OpenCV 和项目本体**。

### 3.1 安装 CMake

1. 安装 CMake（建议 4.1+，本项目 `CMakeLists.txt` 最低要求为 4.1）。
2. 配置环境变量：
   - `CMAKE_HOME` = `C:\Program Files\CMake`
   - `Path` 追加 `C:\Program Files\CMake\bin`
3. 验证：

```powershell
cmake --version
```

### 3.2 安装 Qt 6.9（MinGW 13.1 套件）

1. 用 Qt Online Installer 安装：
   - `Qt 6.9.x`
   - `MinGW 13.1.0 64-bit`
   - `Qt Creator`（可选）
2. 配置环境变量（示例路径）：
   - `QT_ROOT` = `D:\Qt\6.9.0\mingw_64`
   - `MINGW_ROOT` = `D:\Qt\Tools\mingw1310_64`
   - `Path` 追加：
     - `$env:QT_ROOT\bin`
     - `$env:MINGW_ROOT\bin`

> 若你使用 Qt 的 **MSVC** 或 **Clang** 套件，后续 OpenCV 必须改用对应编译器构建。

### 3.3 获取并编译 OpenCV（与 Qt 编译器一致）

#### A) Qt = MinGW 13.1（本项目默认）

1. 下载源码：`opencv`（可选 `opencv_contrib`）。
2. 执行编译安装（示例）：

```powershell
cmake -S E:\third_party\opencv -B E:\third_party\opencv-build-mingw `
  -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER=$env:MINGW_ROOT\bin\gcc.exe `
  -DCMAKE_CXX_COMPILER=$env:MINGW_ROOT\bin\g++.exe `
  -DCMAKE_INSTALL_PREFIX=E:\third_party\opencv-install-mingw `
  -DBUILD_TESTS=OFF -DBUILD_PERF_TESTS=OFF -DBUILD_EXAMPLES=OFF

cmake --build E:\third_party\opencv-build-mingw --config Release
cmake --install E:\third_party\opencv-build-mingw --config Release
```

3. 配置环境变量：
   - `OpenCV_DIR` = `E:\third_party\opencv-install-mingw\lib\cmake\opencv4`
   - `Path` 追加 OpenCV 运行库目录（按实际安装目录）

#### B) Qt = MSVC / Clang

- **MSVC 示例**：`-G "Visual Studio 17 2022" -A x64`
- **Clang 示例**：`-G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++`

最终原则不变：**OpenCV 与 Qt Kit 编译器 ABI 必须一致**，否则链接/运行会失败。

## 4. 编译生成可执行文件

### 4.1 配置与构建

```powershell
cd E:\Code\graduation project\nurse

cmake -S . -B cmake-build-debug -G Ninja `
  -DCMAKE_PREFIX_PATH=$env:QT_ROOT

cmake --build cmake-build-debug
```

生成文件：`cmake-build-debug\nurse.exe`

### 4.2 运行

```powershell
.\cmake-build-debug\nurse.exe
```

## 5. 部署（重点）

### 5.1 自动部署（构建后）

`CMakeLists.txt` 在 Windows 下会尝试调用 `windeployqt`（若在 PATH 中可找到），自动拷贝 Qt 运行依赖到 `nurse.exe` 同目录。

### 5.2 手动部署（推荐用于打包发布）

1. 新建发布目录（如 `release\`），复制：
   - `nurse.exe`
   - `config.ini`（首次可不带，程序会在同目录生成）
2. 执行：

```powershell
windeployqt --no-opengl-sw --no-translations release\nurse.exe
```

3. 若使用 MinGW，确认同目录包含运行时 DLL（如 `libstdc++-6.dll`、`libgcc_s_seh-1.dll`、`libwinpthread-1.dll`）。
4. 将 `release\` 整体分发到目标机器（无需安装 Qt 开发环境）。

## 6. 使用说明

1. **先启动后端服务**（需提供以下接口）：
   - REST: `GET /api/wards/list`
   - REST: `GET /api/wards/{wardCode}/rooms`
   - WebSocket: `ws://{host}:{port}/ws/nurse`（或 443 端口时 `wss://`）
2. 启动 `nurse.exe`。
3. 切换到“设置”页，填写服务端地址与端口，点击“保存”。
4. 回到“主页”，选择病区后即可查看床位状态、实时数据与告警。
5. 顶部 `WS` 状态可观察连接、订阅、实时同步与异常状态。

## 7. 配置文件

配置文件位置：`nurse.exe` 同目录 `config.ini`

```ini
[Network]
serverHost=127.0.0.1
serverPort=8080
```


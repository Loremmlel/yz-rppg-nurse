# AGENTS.md

## Scope
- 适用于本仓库（Qt6/C++20 护士站桌面端），入口在 `src/main.cpp`，构建由 `CMakeLists.txt` 定义。
- 未发现现有 AI 规则文件（如 `README.md`/`AGENTS.md`/`.github/copilot-instructions.md`），请以源码约定为准。

## Architecture Map (先读这些文件)
- 启动链路：`src/main.cpp` -> `src/core/AppController.cpp` -> `src/ui/MainWindow.cpp`。
- 编排层在 `AppController`：连接 Service/UI 信号槽，管理 `WebSocketClient` 线程生命周期（`moveToThread` + `Qt::QueuedConnection`）。
- 页面层核心是 `src/ui/pages/HomePage.cpp`：左侧床位卡、右侧警报卡、顶部病区/时钟/WS 状态。
- 数据服务分层：REST 在 `src/service/WardService.cpp` + `src/service/ApiClient.cpp`，实时在 `src/service/WebSocketClient.cpp`。
- 配置中心：`src/service/ConfigService.cpp`（`config.ini` 与可执行文件同目录）；变更通过 `configChanged` 广播给 API/WS。

## Data Flow You Must Preserve
- 病区切换由 `HomePage::wardChanged` 触发两条链路：
  - `WardService::fetchRooms(wardCode)` 拉取静态房间/床位。
  - `WebSocketClient::setWardSubscription(wardCode)` 更新订阅。
- UI 展示采用“静态基线 + 实时覆盖”模式：
  - 基线来自 `Room::fromJson` / `Bed::fromJson`（REST）。
  - 实时值缓存在 `HomePage::m_realtimeByBedId`，通过 `mergeRealtime`/`applyRealtimeToVisibleBeds` 覆盖显示。
- WS 增量更新有版本连续性约束：`HomePage::handleBatchUpdate` 检测 `fromVersion` 断档后会 `emit wardChanged(...)` 触发重订阅。
- 警报聚合在 `AlarmStateStore`：用 `alarmEventId` 或 `bedId+alarmType` 生成 key，并用 `key|type|timestamp` 去重。

## Integration Contracts (按现有协议改)
- REST:
  - `GET /api/wards/list` -> `QStringList wardCode`
  - `GET /api/wards/{wardCode}/rooms` -> `QVector<Room>`
- WebSocket: `ws(s)://{host}:{port}/ws/nurse`（`WebSocketClient::buildUrl`）。
- 已处理消息类型（`HomePage::onWsTextMessage`）：`subscribed`、`snapshot`、`vitals.batch_update`、`alarm.trigger`、`alarm.resolve`、`error`、`pong`。
- 订阅消息由客户端发送：`subscribe` / `unsubscribe`，含 `requestId` 与 `wardCode`。

## Project Conventions (非通用，务必遵守)
- Model 使用 header-only `static fromJson(...)`（见 `src/model/Patient.h`、`src/model/Bed.h`、`src/model/Room.h`）。
- 文字常量优先 `QStringLiteral`；对象 ID 多用 `long long`/`qint64` 与后端对齐。
- QSS 强依赖 `objectName`/动态属性：例如 `QLabel#wsStatus[state="..."]`、`QFrame#bedCard[severity="..."]`。
- 改动动态属性或 `objectName` 后需刷新样式（`style()->unpolish/polish`，见 `BedCard.cpp`、`HomePage.cpp`、`AlertCard.cpp`）。
- `RoomCard` 目前未接入主流程（仅在 `src/ui/widgets/RoomCard.*` 定义）；新增功能优先沿 `HomePage` 当前网格实现。

## Dev Workflow (Windows/PowerShell)
- 配置：`cmake -S . -B cmake-build-debug -G Ninja`
- 构建：`cmake --build cmake-build-debug`
- 运行：`./cmake-build-debug/nurse.exe`
- 本仓库当前未发现测试目录/测试目标；修改后优先检查 IDE 报错与信号槽连接是否仍闭环。


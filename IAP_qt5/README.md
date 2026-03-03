# IAP_Programmer Qt5 工程

将原 Python (Tkinter / CustomTkinter) 版本移植为纯 C++ Qt 5.15 工程。

## 工程结构

```
IAP_Programmer_Qt5/
├── IAP_Programmer.pro   ← qmake 工程文件
└── src/
    ├── main.cpp            主入口
    ├── mainwindow.h/.cpp   主窗口（对应原 IAPProgrammer 类）
    ├── progressdialog.h/.cpp 进度条对话框
    ├── iapcore.h/.cpp      串口下载核心逻辑（在独立 QThread 运行）
    ├── hexparser.h/.cpp    .HEX / .BIN 文件解析 + CRC32 计算
    └── mainwindow.ui       Qt Designer 占位文件
```

## 依赖模块

| Qt 模块        | 用途                          |
|----------------|-------------------------------|
| `QtCore`       | 基础类型、线程、Timer         |
| `QtWidgets`    | UI 控件                       |
| `QtSerialPort` | 串口通信（替换 pyserial）     |

## 编译方法

### Qt Creator（推荐）
1. 打开 Qt Creator → 打开项目 → 选择 `IAP_Programmer.pro`
2. 选择 **Qt 5.15** 套件（MSVC 或 MinGW）
3. 点击 **构建** ▶

### 命令行
```bash
cd IAP_Programmer_Qt5
qmake IAP_Programmer.pro
make          # Linux/macOS
nmake         # Windows MSVC
mingw32-make  # Windows MinGW
```

## 功能对照

| 原 Python 功能                        | Qt5 实现                          |
|--------------------------------------|-----------------------------------|
| `customtkinter` 控件                 | 纯 Qt Widgets + QSS 样式          |
| `tkinterdnd2` 拖放                   | `dragEnterEvent` / `dropEvent`    |
| `serial.tools.list_ports`            | `QSerialPortInfo::availablePorts` |
| `pyserial` 串口通信                  | `QSerialPort`                     |
| `threading.Thread` 下载线程          | `QThread` + `moveToThread`        |
| `CTkProgressBar` 进度对话框          | `ProgressDialog` (QDialog)        |
| CRC32 查表法                         | `HexParser::calcCrc32`（同算法）  |
| `.HEX` Intel HEX 解析                | `HexParser::parseHex`             |
| `.BIN` 二进制解析                    | `HexParser::parseBin`             |

## 通信协议（与原版完全一致）

```
握手:   TX 5A A5  → RX CC DD
开始:   TX 5A 01  → RX CC DD
数据块: TX [0x31][addr 4B BE][2048B data][checksum 1B]  → RX CC DD
结束:   TX 5A 02  → RX (any)
```

## 全平台兼容性

| 平台 | 串口名格式 | 注意事项 |
|------|-----------|---------|
| **Windows** | `COM1` ~ `COM256` | 无需额外权限；`windeployqt` 自动打包 DLL |
| **macOS** | `/dev/cu.xxx` 或 `/dev/tty.xxx` | 系统偏好设置 → 隐私 → 串口，首次使用需授权 |
| **Linux** | `/dev/ttyUSB0` `/dev/ttyACM0` `/dev/ttyS0` | 用户须加入 dialout 组：`sudo usermod -aG dialout $USER` |

`extractComPort()` 函数已覆盖三个平台的串口名正则，`QSerialPortInfo` 枚举也全平台一致。

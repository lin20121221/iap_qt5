QT += core gui widgets serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET   = IAP_Programmer
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/progressdialog.cpp \
    src/hexparser.cpp

HEADERS += \
    src/mainwindow.h \
    src/progressdialog.h \
    src/iapcore.h \
    src/hexparser.h

# ── Windows ────────────────────────────────────────────────────────────────
win32 {
    # 应用程序图标（可选，放一个 app.ico 在项目根目录即生效）
    ##RC_ICONS = app.ico
    # 生成独立可执行文件时自动拷贝 Qt DLL（windeployqt）
    QMAKE_POST_LINK += windeployqt $$shell_quote($$OUT_PWD/$$TARGET.exe) || true
}

# ── macOS ──────────────────────────────────────────────────────────────────
macx {
    QMAKE_INFO_PLIST = Info.plist     # 可选，提供自定义 plist
    # 串口权限：需在 Info.plist 中声明或让用户手动授权
    # macOS 串口名格式：/dev/cu.xxx  由 QSerialPortInfo 自动枚举
}

# ── Linux ──────────────────────────────────────────────────────────────────
unix:!macx {
    # 串口访问：用户须在 dialout 组：sudo usermod -aG dialout $USER
    target.path = /usr/local/bin
    INSTALLS += target
}

# ── 通用部署 ───────────────────────────────────────────────────────────────
qnx: target.path = /tmp/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

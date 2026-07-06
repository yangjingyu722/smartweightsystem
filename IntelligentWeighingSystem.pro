QT += core gui quick qml sql network

CONFIG += c++11

# 进迭时空 K1 Muse Pi Pro (RISC-V) 嵌入式适配
contains(QMAKE_SPEC,.*linux.*) {
    message("Building for Embedded Linux (K1 Muse Pi Pro)")
    target.path = /opt/SmartRetail/bin
    INSTALLS += target

    # RISC-V 嵌入式优化
    QMAKE_CFLAGS += -O2 -march=rv64gc
    QMAKE_CXXFLAGS += -O2 -march=rv64gc

    # Wayland 显示后端
    QMAKE_LFLAGS += -lwayland-client
}

DEFINES += QT_DEPRECATED_WARNINGS

# 编译时将源码目录写入宏，供运行时定位 vision_daemon.py 等脚本
SR_SOURCE_DIR = $$PWD
DEFINES += SR_SOURCE_DIR=\\\"$$SR_SOURCE_DIR\\\"

# 源文件
SOURCES += \
    main.cpp \
    src/database/DBManager.cpp \
    src/database/AsyncDbReader.cpp \
    src/database/DbSignalProxy.cpp \
    src/database/AsyncDbProxy.cpp \
    src/communication/SensorComm.cpp \
    src/communication/VisionComm.cpp \
    src/communication/AntiFraudComm.cpp \
    src/communication/MqttClient.cpp \
    src/business/CheckoutService.cpp \
    src/business/AlarmService.cpp \
    src/business/EnvironmentService.cpp \
    src/business/WarehouseService.cpp \
    src/utils/Logger.cpp \
    src/cloud/CloudService.cpp \
    src/camera/CameraCapture.cpp

# 头文件
HEADERS += \
    src/database/DBManager.h \
    src/database/AsyncDbReader.h \
    src/database/DbSignalProxy.h \
    src/database/AsyncDbProxy.h \
    src/communication/SensorComm.h \
    src/communication/VisionComm.h \
    src/communication/AntiFraudComm.h \
    src/communication/MqttClient.h \
    src/business/CheckoutService.h \
    src/business/AlarmService.h \
    src/business/EnvironmentService.h \
    src/business/WarehouseService.h \
    src/utils/Logger.h \
    src/cloud/CloudService.h \
    src/camera/CameraCapture.h \
    src/camera/FrameImageProvider.h

# QML 资源
RESOURCES += qml.qrc

# 翻译文件
TRANSLATIONS += IntelligentWeighingSystem_zh_CN.ts

QML_IMPORT_PATH =
QML_DESIGNER_IMPORT_PATH =

# 默认部署路径
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/SmartRetail/bin
!isEmpty(target.path): INSTALLS += target

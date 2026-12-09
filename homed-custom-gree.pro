include(../homed-common/homed-common.pri)

HEADERS += \
    aes.h \
    cipher.h \
    controller.h \
    device.h

SOURCES += \
    aes.cpp \
    cipher.cpp \
    controller.cpp \
    device.cpp

QT += network

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

SOURCES += \
    decision_module.cpp \
    entrypoint.cpp \
    logic.c \
    main.cpp \
    mainwindow.cpp \
    matrix.c \
    viewport.cpp

HEADERS += \
    app_context.h \
    decision_module.h \
    surface_data.h \
    matrix.h \
    mainwindow.h \
    realspinbox.h \
    viewport.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

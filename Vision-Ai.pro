#-------------------------------------------------
#
# Vision-Ai —— 图像显示 / 日志 / 参数配置 控件示例程序
#
# 控件源码在 widgets/ 下，通过 widgets.pri 纳入本工程；
# 其他工程只需 include(widgets.pri) 即可复用这些控件。
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# 源码为 UTF-8 编码，MSVC 下强制按 UTF-8 解析，避免中文注释/字符串乱码
msvc: QMAKE_CXXFLAGS += /utf-8

DEFINES += QT_DEPRECATED_WARNINGS

# 控件源码与示例程序
include($$PWD/widgets.pri)

SOURCES += \
    demo/main.cpp \
    demo/mainwindow.cpp

HEADERS += \
    demo/mainwindow.h

FORMS += \
    demo/mainwindow.ui

#-------------------------------------------------
#
# widgets.pri —— 可复用控件清单
#
# 用法：在任意 qmake 工程的 .pro 里加一行
#     include(<本文件路径>/widgets.pri)
# 即可使用 ImageDisplayWidget / LogWidget / AppConfig。
#
#-------------------------------------------------

INCLUDEPATH += $$PWD/widgets
DEPENDPATH  += $$PWD/widgets

# 控件以源码形式编入宿主程序，导出宏需生效为 Q_DECL_EXPORT
DEFINES += IMAGE_DISPLAY_WIDGET_LIBRARY

HEADERS += \
    $$PWD/widgets/appconfig.h \
    $$PWD/widgets/imagedisplaywidget.h \
    $$PWD/widgets/logwidget.h

SOURCES += \
    $$PWD/widgets/appconfig.cpp \
    $$PWD/widgets/imagedisplaywidget.cpp \
    $$PWD/widgets/logwidget.cpp

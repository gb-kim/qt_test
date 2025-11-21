QT += quick virtualkeyboard

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Refer to the documentation for the
# deprecated API to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS
DEFINES += _WIN32_WINNT=0x0A00

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        thread/CommCDMA.cpp \
        GlobalVariable.cpp \
        view/LogListModel.cpp \
        lib/MQTT.cpp \
        view/MainViewModel.cpp \
        view/MainWindow.cpp \
        main.cpp

RESOURCES += qml.qrc

LIBS += -lws2_32

# Additional import path used to resolve QML modules in Qt Creator's code model
QML_IMPORT_PATH =

# Additional import path used to resolve QML modules just for Qt Quick Designer
QML_DESIGNER_IMPORT_PATH =

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    thread/CommCDMA.h \
    GlobalVariable.h \
    IFaceSingleton.h \
    view/LogListModel.h \
    lib/MQTT.h \
    view/MainViewModel.h \
    view/MainWindow.h

DISTFILES +=

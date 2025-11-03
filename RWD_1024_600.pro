QT += core gui
QT += widgets
QT += serialport
QT += serialbus
QT += charts
QT += network
QT += multimedia
QT += printsupport
QT += xml
QT += qml
QT += sql

requires(qtConfig(combobox))

CONFIG += c++17
#CONFIG -= app_bundle

#TARGET = modbusmaster
#TARGET = terminal
TEMPLATE = app

#greaterThan(QT_MAJOR_VERSION, 4): QT += widgets


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += RWD_USE

#DEFINES += AVERAGE //  если необходимо усреднение


SOURCES += \
    alarmwindow.cpp \
    chart_RWD.cpp \
    date_selection.cpp \
    main.cpp \
    mainwindow.cpp \
    qcustomplot.cpp \
    rwd.cpp \
    settingsdialog.cpp \
    soundplayer.cpp

HEADERS += \
    alarmwindow.h \
    chart_RWD.h \
    constants.h \
    date_selection.h \
    mainwindow.h \
    qcustomplot.h \
    rwd.h \
    settingsdialog.h \
    soundplayer.h

FORMS += \
    alarmwindow.ui \
    chart_RWD.ui \
    date_selection.ui \
    mainwindow.ui \
    rwd.ui \
    settingsdialog.ui


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES +=

win32:CONFIG(release, debug|release): LIBS += -L$$PWD/Lib/limereport/release/ -llimereport
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD/Lib/limereport/debug/ -llimereportd

INCLUDEPATH += $$PWD/Lib/limereport/include
DEPENDPATH += $$PWD/Lib/limereport/include

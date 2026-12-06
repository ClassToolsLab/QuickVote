include(../../deps/WECore/WEPaths.pri)

QT += core gui widgets
QT += statemachine
CONFIG += c++20

TEMPLATE = lib
CONFIG += plugin
TARGET = VotePlugin

LIBS += -luser32 -lshell32

win32 {
    CONFIG(debug, debug|release) {
        DESTDIR = ../../src/debug/$$WE_PACKAGES_DIR/QuickVote
    } else {
        DESTDIR = ../../src/release/$$WE_PACKAGES_DIR/QuickVote
    }
}
win32:CONFIG(release, debug|release): LIBS += -L../../src/release -lrostercore -lwecore
else:win32:CONFIG(debug, debug|release): LIBS += -L../../src/debug/ -lrostercore -lwecore
unix {
    target.path = $$[QT_INSTALL_PLUGINS]/generic
}
!isEmpty(target.path): INSTALLS += target

INCLUDEPATH += ../../deps/WECore/include
INCLUDEPATH += ../../deps/RosterCore/include
include(../../deps/WECore/WECore.pri)

SOURCES += \
    voteplugin.cpp \
    votepage.cpp \
    votestore.cpp \
    ballotpage.cpp \
    managepage.cpp \
    polleditordialog.cpp \
    resultpage.cpp

HEADERS += \
    voteplugin.h \
    votepage.h \
    votestore.h \
    ballotpage.h \
    managepage.h \
    polleditordialog.h \
    resultpage.h

RESOURCES += \
    resources.qrc

DISTFILES += \
    metadata.json

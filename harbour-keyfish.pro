TEMPLATE = app
TARGET = harbour-keyfish
QT += core gui qml quick network dbus
CONFIG += sailfishapp c++11 link_pkgconfig
PKGCONFIG += sailfishapp openssl
SOURCES += src/main.cpp src/backend.cpp src/totp.cpp src/otpauth.cpp src/protonimport.cpp src/vault.cpp src/quickaccess.cpp src/quickservice.cpp src/quickidentity.cpp src/quickclient.cpp src/quickprobe.cpp
HEADERS += src/backend.h src/totp.h src/otpauth.h src/protonimport.h src/vault.h src/quickaccess.h src/quickservice.h src/quickidentity.h src/quickclient.h src/quickprobe.h
DISTFILES += qml/harbour-keyfish.qml harbour-keyfish.desktop rpm/harbour-keyfish.spec
appqml.path = /usr/share/harbour-keyfish
appqml.files = qml
desktopfile.path = /usr/share/applications
desktopfile.files = harbour-keyfish.desktop
INSTALLS += appqml desktopfile

icon86.path = /usr/share/icons/hicolor/86x86/apps
icon86.files = icons/86x86/harbour-keyfish.png
INSTALLS += icon86
DISTFILES += icons/86x86/harbour-keyfish.png
icon108.path = /usr/share/icons/hicolor/108x108/apps
icon108.files = icons/108x108/harbour-keyfish.png
INSTALLS += icon108
DISTFILES += icons/108x108/harbour-keyfish.png
icon128.path = /usr/share/icons/hicolor/128x128/apps
icon128.files = icons/128x128/harbour-keyfish.png
INSTALLS += icon128
DISTFILES += icons/128x128/harbour-keyfish.png
icon172.path = /usr/share/icons/hicolor/172x172/apps
icon172.files = icons/172x172/harbour-keyfish.png
INSTALLS += icon172
DISTFILES += icons/172x172/harbour-keyfish.png

# Experimental in-memory quick access user service
quickunit.path = /usr/lib/systemd/user
quickunit.files = systemd/harbour-keyfish-quick.service
INSTALLS += quickunit
DISTFILES += systemd/harbour-keyfish-quick.service

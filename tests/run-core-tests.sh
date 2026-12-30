#!/bin/sh
set -eu
workdir="$(mktemp -d "${TMPDIR:-/tmp}/keyfish-tests.XXXXXX")"
trap 'rm -rf "$workdir"' EXIT HUP INT TERM
c++ -std=c++11 -Wall -Wextra -Werror src/totp.cpp tests/totp_test.cpp -lcrypto -o "$workdir/totp"
"$workdir/totp"
c++ -std=c++11 -Wall -Wextra -Werror src/totp.cpp src/otpauth.cpp tests/otpauth_test.cpp -lcrypto -o "$workdir/uri"
"$workdir/uri"
c++ -std=c++11 -Wall -Wextra -Werror src/vault.cpp tests/vault_test.cpp -lcrypto -o "$workdir/vault"
"$workdir/vault"
c++ -std=c++11 -fPIC -Wall -Wextra -Werror src/otpauth.cpp src/protonimport.cpp tests/protonimport_test.cpp $(pkg-config --cflags --libs Qt5Core) -o "$workdir/proton"
"$workdir/proton"
printf '%s\n' 'Proton JSON synthetic tests passed'

"$(qmake -qt=5 -query QT_HOST_BINS)/moc" src/backend.h -o "$workdir/moc_backend.cpp"
"$(qmake -qt=5 -query QT_HOST_BINS)/moc" src/quickclient.h -o "$workdir/moc_quickclient.cpp"
c++ -std=c++11 -fPIC -Wall -Wextra -Werror -Wno-error=deprecated-copy -Isrc \
    src/backend.cpp src/totp.cpp src/otpauth.cpp src/protonimport.cpp src/vault.cpp src/quickclient.cpp src/quickidentity.cpp \
    "$workdir/moc_backend.cpp" "$workdir/moc_quickclient.cpp" tests/backend_test.cpp \
    $(pkg-config --cflags --libs Qt5Core Qt5Gui Qt5Network Qt5DBus) -lcrypto -o "$workdir/backend"
"$workdir/backend"

c++ -std=c++11 -Wall -Wextra -Werror src/quickaccess.cpp tests/quickaccess_test.cpp -lcrypto -o "$workdir/quickaccess"
"$workdir/quickaccess"

"$(qmake -qt=5 -query QT_HOST_BINS)/moc" src/quickclient.h -o "$workdir/moc_quickclient.cpp"
c++ -std=c++11 -fPIC -Wall -Wextra -Werror -Wno-error=deprecated-copy -Isrc \
    src/quickclient.cpp src/quickidentity.cpp "$workdir/moc_quickclient.cpp" \
    tests/quickclient_test.cpp $(pkg-config --cflags --libs Qt5Core Qt5Network Qt5DBus) \
    -o "$workdir/quickclient"
"$workdir/quickclient"

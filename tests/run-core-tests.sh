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

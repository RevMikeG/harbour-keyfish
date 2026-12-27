# Development status

Keyfish is planned as an offline Sailfish OS authenticator. This is early development: the repository contains a TOTP core, an OTP URI parser and a Proton Authenticator JSON parser. There is no app interface, secure vault, QR support, backup, or RPM. Do not rely on it for account access or use real secrets yet.

## Core tests

On a system with a C++11 compiler and OpenSSL development headers:

```sh
c++ -std=c++11 -Wall -Wextra -Werror src/totp.cpp tests/totp_test.cpp -lcrypto -o /tmp/keyfish-totp-test
/tmp/keyfish-totp-test
c++ -std=c++11 -Wall -Wextra -Werror src/totp.cpp src/otpauth.cpp tests/otpauth_test.cpp -lcrypto -o /tmp/keyfish-otpauth-test
/tmp/keyfish-otpauth-test
```

The TOTP tests cover RFC 6238 SHA-1, SHA-256 and SHA-512 vectors. Both core tests have passed in the development environment.

## Proton import parser

The parser targets unencrypted version 1 Proton Authenticator JSON exports. Unsupported or invalid entries are reported by position. It does not yet save imported entries, detect duplicates, or support encrypted exports. The parser and its synthetic-data test require Qt 5 development headers and **have not yet been compiled or tested** in this environment:

```sh
c++ -std=c++11 -fPIC -Wall -Wextra -Werror src/otpauth.cpp src/protonimport.cpp tests/protonimport_test.cpp $(pkg-config --cflags --libs Qt5Core) -o /tmp/keyfish-proton-test
/tmp/keyfish-proton-test
```

Sailfish SDK compilation, secure storage implementation and device testing remain necessary.

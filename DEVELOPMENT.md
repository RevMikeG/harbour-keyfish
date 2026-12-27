# Development status

Keyfish is planned as an offline Sailfish OS authenticator. This is early development: the repository contains a TOTP core, an OTP URI parser and a Proton Authenticator JSON parser and a password-protected vault envelope. An experimental Sailfish interface, vault integration and RPM specification are now present, but have not been built or tested with the Sailfish SDK. There is no QR support, backup workflow, or built RPM. Do not rely on it for account access or use real secrets yet.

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

The parser targets unencrypted version 1 Proton Authenticator JSON exports. Unsupported or invalid entries are reported by position. The experimental interface saves imported entries and skips duplicates; this integration has not been tested with Qt or Sailfish. Encrypted exports are not supported. The parser and its synthetic-data test require Qt 5 development headers and **have not yet been compiled or tested** in this environment:

```sh
c++ -std=c++11 -fPIC -Wall -Wextra -Werror src/otpauth.cpp src/protonimport.cpp tests/protonimport_test.cpp $(pkg-config --cflags --libs Qt5Core) -o /tmp/keyfish-proton-test
/tmp/keyfish-proton-test
```

Sailfish SDK compilation, secure storage implementation and device testing remain necessary.

## Vault envelope

The vault encryption component uses OpenSSL AES-256-GCM and PBKDF2-HMAC-SHA256 with a random salt and nonce. It only processes in-memory data; it does not yet save files, integrate with Sailfish Secrets, or provide a complete password and backup workflow. It has not been independently audited. Round-trip, wrong-password and tamper tests passed in the development environment:

```sh
c++ -std=c++11 -Wall -Wextra -Werror src/vault.cpp tests/vault_test.cpp -lcrypto -o /tmp/keyfish-vault-test
/tmp/keyfish-vault-test
```

## Experimental Sailfish app

The prototype can create and unlock a password-protected vault, import a plaintext Proton JSON file by path, show TOTP codes, copy them temporarily and lock on backgrounding. These UI and storage paths are **untested** and are not suitable for real accounts. No QR scanner, graphical file picker, entry management, encrypted backup workflow, app icon or built RPM exists yet. Build, security review and testing on a Sailfish device are required.

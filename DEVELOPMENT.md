# Development status

Keyfish is planned as an offline Sailfish OS authenticator with Proton Authenticator import. This is early development: only a TOTP calculation core and tests are present. There is no app interface, secure vault, importer, QR support, backup, or RPM. Do not rely on it for account access or use real secrets yet.

Run the core tests on a system with a C++11 compiler and OpenSSL headers:

```sh
c++ -std=c++11 -Wall -Wextra -Werror src/totp.cpp tests/totp_test.cpp -lcrypto -o /tmp/keyfish-totp-test
/tmp/keyfish-totp-test
```

The tests cover RFC 6238 vectors for SHA-1, SHA-256 and SHA-512. Sailfish build and device testing remain necessary.

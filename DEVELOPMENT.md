# Development

Keyfish 0.1.0 is a beta. The aarch64 build and device workflows have been tested on a Sailfish phone; armv7hl and i486 builds and device/emulator behaviour still need verification.

Run the synthetic tests in the Sailfish SDK:

```sh
sfdk build-shell sh tests/run-core-tests.sh
```

The suite tests RFC 6238 vectors, URI validation, encrypted vault round trips and tampering, Proton JSON parsing, and isolated import and restore. It does not access a real vault.

Build all targets using the SDK and check each RPM's dependencies and contents. Before publishing, confirm the device-tested candidate matches the release commit and that architecture builds have passed.

See SECURITY.md for security limitations and README.md for usage.

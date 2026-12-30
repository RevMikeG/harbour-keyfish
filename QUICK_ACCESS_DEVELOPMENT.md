# Quick access development status

This branch is experimental and must not be released or used with real vault credentials.

The helper caches the verified vault password in memory for a fixed eight-hour window and uses a six-digit PIN with a five-failure limit. Its PIN configuration is volatile and is lost if the helper stops or the device reboots. An experimental settings and unlock UI is connected, but has not been tested on a Sailfish device.

The helper authenticates the connecting app using peer credentials and the installed executable's inode. That alone is not complete mutual authentication, and the same-user process threat model must be reviewed.

An experimental client checks the connected service against the user service manager's main PID, active state, root-owned pinned unit file and absence of overrides before transmitting any request. It fails closed if verification is unavailable. The helper protects its memory with PR_SET_DUMPABLE=0. The prototype application uses this check before sending a PIN or password; do not use real credentials until device testing and review are complete.

The prototype has not yet been tested on a Sailfish device. Required checks include manager identity and sandbox permissions, a fake-server no-secret test, service lifetime across closing and reopening the app, expiry including suspend and clock changes, process replacement, incorrect PINs, vault recovery and systemd restart. Tests are not an independent security audit.

Full-password unlock must remain available if quick access is disabled, expires, or fails.

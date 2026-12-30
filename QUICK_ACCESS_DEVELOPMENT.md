# Quick access development status

This branch is experimental and must not be released or used with real vault credentials.

The PIN state and helper are prototypes. They are not connected to the app UI. The helper caches the verified vault password in memory for a maximum of eight hours, uses a six-digit PIN with a five-failure limit, and clears its cached credential on expiry. Its configuration is currently volatile and is lost if the helper stops or the device reboots.

## Blocking security requirement

The helper authenticates the connecting executable using peer credentials and the installed executable's inode. This is not by itself complete mutual authentication. The application must also authenticate the service before sending a password or PIN; otherwise a process impersonating the socket could receive them.

The helper sets PR_SET_DUMPABLE=0 to protect its memory. On a Linux test host, that also prevented another process with the same UID from resolving /proc/<helper-pid>/exe. Do not remove that protection merely to make the check pass, and do not rely on process name, PID or socket path alone as proof of server identity.

An executable's path or inode alone does not prove that its code was loaded without hostile environment injection. Review the actual Sailfish sandbox and session architecture before deciding how to authenticate both sides. Keyfish must continue to allow full-password unlock if quick access fails.

The helper has not been verified to survive app close, or to communicate across separate Sailjail invocations. Unit tests cover only the state object; neither the IPC protocol nor service lifecycle has had device or independent security testing.

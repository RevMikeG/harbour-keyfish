# Security notes

Keyfish is beta software and has not received an independent security audit. No software can guarantee account security.

- The local vault and backup use AES-256-GCM with a key derived from the vault password using PBKDF2-HMAC-SHA256. Backups require the vault password; keep the password and a separate secure backup available.
- While a vault is unlocked, authentication secrets and the password are present in application memory. Locking clears the application's main copies, but Qt and C++ may retain additional copies; memory erasure is not guaranteed.
- The vault locks after 60 seconds in the background. Closing the application ends the unlocked session. Protect the phone with a device lock.
- Unencrypted Proton exports and QR setup codes contain authentication secrets. Do not send them to developers or publish them. Remove temporary plain-text exports after confirming import; keep recovery codes and a separate secure backup.
- QR scanning uses Sailfish's QR-filter plugin and its local decoding service. Camera frames and decoded results are handled by that service as well as Keyfish. The upstream implementation inspected during development does not deliberately log decoded QR results; the installed version and complete service security have not been independently audited.
- Sailfish on the tested device loads OpenSSL 3 for Keyfish and OpenSSL 1.1 through Qt Network. Both libraries were present; further compatibility and security testing is needed.
- Existing tests cover RFC 6238 vectors, synthetic Proton imports, invalid inputs, encrypted-vault authentication and isolated restore. Tests do not constitute an audit.

Do not report a vulnerability by posting authentication secrets, vault files, passwords or personal account data in a public issue.

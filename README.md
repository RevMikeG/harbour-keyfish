# Keyfish

Keyfish is a native Sailfish OS authenticator for time-based one-time passwords (TOTP). It works offline and can import unencrypted Proton Authenticator JSON exports.

**0.1.0 beta:** Keyfish has not had an independent security audit. Keep your existing authenticator, a separate encrypted backup and your account recovery codes until you have verified your accounts and recovery arrangements.

## Features

- Generate TOTP codes offline with SHA-1, SHA-256 or SHA-512, including non-default code lengths and periods.
- Import unencrypted Proton Authenticator version 1 JSON exports; invalid and unsupported entries are reported by position.
- Add TOTP accounts by scanning a setup QR code or entering an otpauth URI.
- Search accounts, tap to copy a code, and press and hold to remove an account.
- Password-protected encrypted local vault; change the vault password and lock automatically after 60 seconds in the background.
- Encrypted vault backup to Downloads and restore to a fresh vault.
- Active cover with the time until the next code refresh.

Keyfish does not sync with Proton Authenticator. Imports are snapshots; later changes must be added separately. HOTP, Steam-specific codes, encrypted Proton exports and fingerprint unlock are not currently supported.

## Installing

Download the RPM for your device architecture from the release, transfer it to your Sailfish device, and install it with the device's package installer. Camera access is needed to scan QR codes, and Downloads access is needed for imports and backups. QR scanning uses an included decoder and does not need a separate QR-filter package.

## First use

1. Create a vault with a password of at least 12 characters. Keep the password safe: it is required to open the vault and its backups.
2. Pull down **Manage accounts** to scan a setup QR code, enter an otpauth URI, or choose a Proton Authenticator JSON export from Downloads. A file path can also be entered manually.
3. For a Proton export, check the import message for skipped entries and compare accounts and current codes against Proton Authenticator. Correct clock settings are necessary for TOTP.
4. Keep Proton Authenticator and independent account recovery codes until you have confirmed every account.

A plain-text Proton export contains the secret keys used to generate your codes. Transfer it locally, avoid sharing or uploading it, and remove the temporary file after a successful import while retaining a secure independent backup.

## Backup and restore

Pull down **Manage accounts** and select **Save encrypted backup**. The backup is a copy of the encrypted vault in Downloads; store a copy somewhere safe outside the phone. It uses the vault password. Verify that you can recover your accounts and keep service-provided recovery codes separately.

You can change the vault password from **Manage accounts → Change vault password**. Existing backups keep the password they had when created; save a fresh backup afterwards.\n\nRestore is offered on a fresh installation when no vault exists. Enter the encrypted backup file path and the backup's vault password, and select **Restore backup**. Restore will not replace an existing vault. You then unlock with the same password.

## Security and limitations

Keyfish encrypts its vault with AES-256-GCM and a password-derived key using PBKDF2-HMAC-SHA256. It locks after 60 seconds in the background; while unlocked, account secrets and the password are held in application memory. Codes copied to the clipboard are cleared after a short time if the clipboard still contains the copied value.

QR scanning uses the bundled quirc decoder in the app. QR setup codes contain secrets; do not scan them with untrusted software or share them. The application and its dependencies have not undergone an independent security audit. See [SECURITY.md](SECURITY.md).

## Building and tests

Build using the Sailfish SDK and the RPM specification in `rpm/`. Run the synthetic core and isolated vault tests inside the SDK build shell:

```sh
sfdk build-shell sh tests/run-core-tests.sh
```

No real account data is used by these tests.

## Licence

The RPM specification declares GPL-3.0-or-later. See COPYING. The bundled quirc QR decoder is distributed under the ISC licence; see vendor/quirc/LICENSE.

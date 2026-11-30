# Credential protection at rest — design and status

Owner direction (2026-11-10): prefer a **master password** over an OS keychain
dependency. Outstanding task 13.

## Encrypted vault

`CredentialVault` ([credentialvault.h](https://github.com/Token-Ring-Joe/mib-navigator/blob/88647fa082b21f5601015d12336df88999d8e5a3/app/credentialvault.h)) stores a flat map of
`<credentialId>/<field>` to secret bytes in one file.

- PBKDF2-HMAC-SHA256 (600,000 rounds, random 16-byte salt) from the master password.
- AES-256-CBC with a random IV, then HMAC-SHA256 over format, rounds, salt, IV and
  ciphertext (encrypt-then-MAC). A wrong password or any modified byte fails the MAC
  before decryption; a failed unlock never touches the file.
- Only Qt (Core, Network) and the already-bundled libtomcrypt AES are used. No new
  dependency, no libtomcrypt build change.
- Tests (`snmpb.credential-vault`): round trip of binary secrets, no secret visible in
  the file in plain or base64 form, wrong password, tampering of each field, garbage and
  newer-format files, store/lock, password change, removal, unwritable location.

The master password is never stored. Lost password means lost secrets; the non-secret
details (IDs, names, users, protocols) stay in the existing files so secrets can be
re-entered and every credential ID is preserved.

## Responsive password operations (2026-11-29)

Startup unlock, later unlock, Turn on and Change password calculate PBKDF2 through
a cancellable `QProcess` child of the same executable. The helper runs before
QApplication/settings/logging initialization. It receives only password bytes,
salt and iteration count through private pipes; it receives no vault path and
never reads or writes credential files. Passwords and derived keys are absent
from command arguments, environment variables and diagnostics. Long UTF-8
passwords retain the existing input control's range.

The dialog remains responsive with progress feedback and Cancel. Cancelling,
closing its parent or quitting kills the helper and discards its result. The UI
thread alone applies results and owns services, repository migration/rollback
and file commits. Publication checks the operation, password fingerprint,
in-memory revision and exact vault-file hash; a stale result cannot unlock or
overwrite a changed vault.

The format, algorithms and 600,000-round default are unchanged. An unlocked vault
keeps its derived key in memory alongside its already available secrets and
password confirmation state. Ordinary saves reuse that key and salt with a fresh
random IV and MAC, avoiding repeated password calculations. Creating a vault or
changing its password generates a fresh salt. Lock/destruction clears the session
key; saving refuses to overwrite a vault changed externally since unlock.

`snmpb.credential-password-work` exercises production-strength responsiveness,
wrong-password retry and service reload, Cancel and parent destruction, the
accepted 50,000,000-round cancellation case, actual Turn on/Change password
dialogs, long UTF-8 pipe input, stale results and an independent old-format
reference vector. Completion callbacks may close their owner; the prompt checks
its guarded lifetime again before touching widgets. A dedicated sanitizer
regression covers destruction from inside successful unlock completion.
Application startup/restart tests also exercise the packaged
executable's helper mode, including Windows GUI-subsystem builds.

## Wired in (2026-11-10)

Owner decision: the default stays as before (secrets in the credential files); the master
password is an optional setting. No OS keychain or third-party manager backend is built.

- `CredentialSecretStore` ([credentialsecretstore.h](https://github.com/Token-Ring-Joe/mib-navigator/blob/88647fa082b21f5601015d12336df88999d8e5a3/app/credentialsecretstore.h)) is the
  interface the repositories use; `CredentialVault` implements it. A later keychain or
  password-manager backend only has to implement it.
- Keys are `community/<id>/read|write` and `usm/<id>/auth|priv`. Each repository replaces only
  its own prefix.
- A protected save stages secrets in the vault, then commits metadata with blank secret
  fields and a `protected` marker. Secrets for deleted records stay available until the
  metadata stops referencing them. If cleanup is interrupted, the encrypted entries stay
  unreferenced until the next successful save of that repository. If the metadata write
  fails, the repository attempts to restore the old vault. The two files do not form one
  atomic transaction. An interrupted edit can expose a new secret alongside older metadata.
  Locked stores refuse saves and missing secrets are reported as errors.
- `CredentialProtection` ([credentialprotection.h](https://github.com/Token-Ring-Joe/mib-navigator/blob/88647fa082b21f5601015d12336df88999d8e5a3/app/credentialprotection.h)) turns
  protection on, off, changes the password and unlocks. Turning on creates the vault, rewrites
  both files without secrets, and on failure restores the plain files and removes the new
  vault, or keeps the vault if the plain files cannot be restored (it may hold the only copy).
  Turning off rewrites the plain files first and removes the vault only afterwards.
- Services are given the vault only while it exists (`activeSecretStore()`), so with protection
  off nothing changes. `reload()` on both services re-reads the files after an unlock and
  announces the change, which refreshes the connection bar and the SNMPv3 engine users.
- Startup: if a vault exists, the password is asked before the services load. Cancelling
  starts with the credentials locked (names not listed, no secret loaded or sent); the
  Credentials screen offers Unlock.
- SNMPv3 passwords in `usm_users.conf`: nothing in the application writes that file any more
  (`replaceAndSave` has no callers); it is a legacy import read at startup. With protection on
  it is not read. It is never modified or deleted; the "Turn on" confirmation tells the user
  if the file exists, because an older SnmpB may have left passwords in it as readable text.
- Tests: `snmpb.credential-protection` (full workflow with restart, wrong password,
  tampering of the store, locked saves, password change, turn off, failed-write handling) and
  additions to `snmpb.credentials-dialog`.

Known limits: the previous plaintext may still exist in free disk space, backups or editor
swap files after protecting; a forgotten password cannot be recovered (secrets are re-entered,
IDs and names are kept).

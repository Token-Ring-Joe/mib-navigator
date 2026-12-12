# MIB Navigator 1.0.0 release notes

This document describes 1.0.0. The latest public download remains 1.0.0-rc2
until the owner publishes the new release. Platform package checks and desktop acceptance are tracked in the
[release validation record](release-readiness-validation.md).

## Changes since 1.0.0-rc2 (not yet in a published release)

- F1 now opens a complete packaged, offline HTML help set covering first use, MIB
  Library and Profiles, queries, Watch, Macros, traps, settings, security and
  troubleshooting. If an installed help file is missing, the public guide remains
  available as a fallback.
- **Password protection stays responsive.** Startup unlock, later unlock, Turn on
  and Change password show progress and support Cancel. Existing vaults and the
  600,000-round default remain compatible; normal protected saves avoid repeating
  the password calculation. See [the design and validation](credential-protection-design.md).
- Package acceptance now includes startup/restart from extracted archives and
  keyboard, theme and compact-window workflows at 125%, 150% and 200% scaling.
  Native desktop integration and physical input still require owner acceptance.
- **Device engine ID for SNMPv3 credentials.** A credential can carry an optional engine ID
  of one device (Credentials > Device engine ID). Traps and informs from that device then use
  that credential from the first message, even when several credentials share a user name.
  Leave it empty for a credential that applies to any device.
- **Quitting never waits long for a MIB parse.** If a very slow MIB is still being parsed when
  you close MIB Navigator, it now waits at most 5 seconds and then exits instead of staying open.
- **Less memory is held across MIB reloads.** The November 19 Linux Release warning
  cleanup does not imply warning-free Windows/macOS builds. MIB parsing results are unchanged.
- Test-only fix: a timing race in the launch smoke test that failed one CI run.
- The fallback diagnostic formatter retains full pointer addresses on 64-bit Windows.
  Native Windows IPv4/IPv6 conversion functions are selected when the SDK provides them,
  avoiding conflicting DLL declarations. Exact-file dependency tooltips now explain
  why that provider was chosen. Native CI covers these changes; desktop
  acceptance remains separate.
- **Saved MIB environments.** A large profile used to take about a minute to load every time
  MIB Navigator started (for example 396 Extreme Networks Fabric Engine modules). The first load of
  a profile is unchanged, but it is now saved and the next start loads it in about a second.
  Saved copies are checked against the profile, files, parser and build identity;
  changes invalidate them. They live under application data (`SnmpB/mibs/environments`)
  and are safe to delete. Editor Verify uses a temporary parser and leaves the active
  MIB environment available.
- **Results** presents retained responses in Grid, Bindings, and Text as appropriate.
  Filter, sort, or switch between Interpreted and Raw to inspect the same response.
  Table grids have visible cell borders and resizable columns. **Copy Text** and
  **Copy CSV** follow the current filter.
- **The bottom panel** brings together Inspector, Operations, Log, and contextual
  Problems reports. Use **View → Inspector** to inspect a selected value or MIB
  object. Operations shows active work and recent outcomes, with Stop for
  foreground queries and Retry for eligible failed background MIB tasks.
- **Problems** in the connection bar opens the relevant report. Query Problems can
  be filtered and copied. **Show in Log** selects the exact request in the full
  session history. MIB profile diagnostics and background MIB problems have
  separate reports.
- Packaging adds Qt/LGPL notices and inventories, a single version-label source and
  stricter release-tree checks, including rejection of a credential vault. Windows
  cache replacement and native policy fixtures are fixed.
- New Windows packages include the Visual C++ runtime DLLs required by the app
  and Qt. Package checks reject missing runtime DLLs and missing linked guides;
  the recovery handoff is now included. Older published RC2 Windows archives may
  need Microsoft's x64 Visual C++ Redistributable; see the getting-started guide.

## Changes since 1.0.0-rc1

- **Copy as Command.** Right-click an object in the tree and copy the equivalent
  Net-SNMP `snmpget`, `snmpgetnext`, `snmpbulkget` or `snmpwalk` command. SNMPv3
  commands carry passphrase placeholders (Net-SNMP does not prompt for them).
  **With keys (lab use)** writes RFC 3414 master keys instead; the result is
  secret-equivalent, so the status bar warns.
- **Open in Editor** from a Problems entry, and from a right-click on the Library
  list (also Copy file path).
- Problems explains a file with MIB extension that is not a MIB ("Probably not a MIB").
- Watch polls are written to the request Log.
- SNMPv3 traps and informs: every saved credential with the same user name is tried.
- Installation instructions for Windows, macOS and Linux in the README.

## Highlights

- Qt 6 Widgets and CMake with independent patched libsmi, SNMP++ and crypto
  targets; tolerant real-world vendor MIB parsing remains a core requirement.
- Independent Target, reusable Credential and MIB Profile controls. Target
  history remembers the last credential without becoming a saved-device store.
- User-visible configurable MIB collection, global Library/provider/dependency
  knowledge, folder-derived Automatic Profiles and editable Custom Profiles.
- Immutable Profile Environments, actionable MIB Problems, collection-wide
  search, product-profile detection and asynchronous Editor verification.
- SNMPv1/v2c/v3 operations, responsive Walk/Stop, sparse-aware table grids,
  decoded indexes, exact row selection and CSV export.
- Global SNMPv3 context name with captured operation semantics and UTF-8 PDU data.
- Watch definitions save automatically, return paused after restart, and support
  per-row interval edits while retaining target/port/credential/context.
- Watch raw/interpreted values and
  mismatch warnings are shared by Query, Tables, Watch and Traps.
- Typed trap history with active-Profile reinterpretation and Copy source IP;
  request logging with plain-language SNMPv3 refusal explanations.
- Query, MIBs, and Traps workspaces, a shared bottom panel, Light/Dark/Follow
  System themes and consistent smaller-window dialogs.
- MIB Problems text/severity filtering, severity sorting and CSV copy/export
  with full diagnostics/source paths; shared timestamped library logging.
- Discoverable keyboard navigation, usable work-area focus, empty/busy guidance,
  filter recovery messages and safer restored window/splitter geometry.

Graphs/Qwt, Discovery and saved-device/Device Manager features are retired.
Existing `agents.conf` is left untouched and is not migrated. Query Macros (definitions, scalar and exact-instance reads, and table groups with
all, fixed or chosen rows) replace the old Multiple Varbinds dialog, which is retired
together with its SNMP menu and Ctrl+M shortcut. See [milestone 4](query-macros-milestone-4.md).
SET remains a single-object operation. Results shows returned values for
successful SETs and labels requested values as unconfirmed when a SET fails or
gets no answer.

The maintenance follow-up adds shared integer/octet DISPLAY-HINT presentation,
ASCII/UTF-8 and standard textual-convention warnings, complete Counter64 range
checking and undefined-BITS warnings. Received raw data remains available and
unsupported hints retain received presentation. SET range/SIZE alternatives now
accept any permitted alternative. Narrow diagnostic-buffer/UI ownership fixes
reduce measured leaks; scanner token/range-list leaks remain after the pending-node cleanup. See
[maintenance validation](maintenance-five-validation.md).

## Known limitations and release gates

- Owner desktop review and CI for the final changed source remain release gates.
  Earlier three-platform CI covered the November 30 release-readiness checkpoint.
  The latest Results and panel changes need their own native CI run.
  See [release validation](release-readiness-validation.md). Native packages are
  unsigned, and macOS may show a Gatekeeper warning.
- Table/column Watch expansion remains deferred. Query Macros v1 is implemented,
  including captured table execution and grouped Results. Saved watches require explicit Resume after
  restart; no saved values or counter baselines are restored.
- IANA downloads are explicit. Comparable revision metadata is unavailable,
  so automatic Check for Updates is not implemented.
- Broader DISPLAY-HINT/TEXTUAL-CONVENTION checks remain refinements. Watch polls
  are logged; full PDU decoding remains deferred.
- Existing libsmi leaks and platform-specific compiler warnings
  remain. Broad ASAN invalid-access checks do not imply a leak-free application.
  A running parser is not cancellable; shutdown waits up to five seconds before
  exiting the process if it remains busy.
- Credential storage has the at-rest limitations documented in `security.md`;
  password protection is opt-in and OS keychain integration remains deferred.
  The owner chose an English-only release.

See `release-candidate-validation.md` for build/package checks and
`manual-real-device-acceptance.md` for explicitly authorized lab acceptance.
The development-tree record `docs/release-readiness-validation.md` contains current
Linux evidence and the exact manual-validation artifact. Report the executable's
About-box build identity, operating system and observed behavior with an RC issue.

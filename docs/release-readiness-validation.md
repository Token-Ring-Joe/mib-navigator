# Release-readiness validation — 2026-11-28

Owner scope: perform the autonomous steps identified in the project status
review. Work starts from clean `modernize/qt6-cmake` at `67c5ff9f`. This is a
local release-readiness follow-up; the version remains 1.0.0-rc2. The original
validation pass excluded Git writes. On November 28 the owner requested an
immediate project audit and Git/source preservation because of suspected ESXi
instability, authorizing a recovery commit and pushes to the development branch
on origin and nas. See [the recovery handoff](recovery-checkpoint-2026-11-28.md).
No merge, tag, release publication, desktop launch or physical-device SNMP is included.

## Changes and review

- The libsmi fallback diagnostic formatter used `unsigned long` for `%p`,
  truncating address bits on Windows LLP64. It now uses `uintptr_t`. A new
  portable formatting regression supplies upper address bits and checks the
  complete hexadecimal result. No parser grammar or diagnostics golden changed.
- Windows socket-conversion availability is checked by CMake against the SDK
  and `ws2_32`. When available, SDK declarations replace the vendor fallbacks;
  the fallback header no longer redeclares an imported function. Numeric IPv4,
  IPv6 and IPv4-mapped IPv6 round trips are covered without network requests.
  Native Windows CI is still needed for the changed Windows branch.
- The Profiles dependency tooltip now explains `ExactProfileMember` instead of
  returning an empty reason. The existing refresh workflow asserts the text.
- `SNMPB_TEST_TIMEOUT_SCALE` defaults to 1. Slower sanitizer runs may set 3 to
  multiply explicit CTest and child-process deadlines consistently. Assertions,
  operation retry settings and responsiveness thresholds are unchanged.
- A headless application regression blocks the parser worker, closes the real
  window, and checks the five-second deadline, later aboutToQuit saves, settings
  and log flush, and process exit. The block exists only in isolated smoke mode;
  it closes the earlier gap between the engine child-process test and main().
- Startup-close fixtures now explicitly configure a task-owned synthetic MIB
  collection. Their previous empty settings could select the user's default
  Documents collection despite isolating the settings files themselves. The
  reset fixture now creates both isolated settings and the collection before
  every close-state run.
- The release-tree policy omitted `credentials.vault`. A regression first
  reproduced acceptance of a nested vault, then passed after adding the vault
  name to the case-insensitive private-file rejection list. Explicit install
  rules already excluded runtime data; this closes a verification gap rather
  than evidence that a published archive contained credentials.
- Qt-bundling package verification now requires both Qt Base and Qt SVG SPDX
  inventories. A missing-QtSvg regression reproduced the previous acceptance
  gap before the fix. The downloaded November 27 CI archives already include
  all six Base/SVG source/binary/JSON inventories and no private runtime files;
  their manifests and hashes are retained as baseline evidence.
- Current status, macro completion, paused Watch restore, opt-in vault security,
  global context, Log placement, parser shutdown and published/development
  release boundaries are reconciled. Historical validation evidence remains
  dated. The package includes the current macro/protection/validation documents.

Library provider/dependency authority, Automatic/Custom membership, active
Profile plans, immutable Environments and serialized libsmi ownership are
unchanged. No second MIB state owner, parser pointer, stored model index or new
persistence schema is introduced. Editor Verify still restores the live parser
with an uncached parse; first-load and planning performance remain known limits.

## Validation

The November 28 recovery audit verified the retained results against the current
implementation freeze (2,029 files). These are existing completed runs, not a
claim that the emergency audit repeated the entire suite:

- Debug focused: **16/16 passed**; complete deterministic Debug suite:
  **79/79 passed**, including all 27 tolerance scenarios and **5/5 libsmi goldens**,
  in 1,692.27 seconds. Local timeout scale was 2; normal CI defaults to 1.
- Release focused: **19/19 passed**, including the five goldens. The affected
  Release targets built successfully. No complete Release suite is claimed.
- ASAN strict isolated checks: **11/11 passed** with leak detection enabled.
  ASAN startup/shutdown and golden workflows: **13/13 passed** with leak
  detection disabled for the documented parser leaks. The separate full ASAN
  tolerance run has a start log but no completion JSON/XML and no running
  validator at recovery time. Its result is **unknown/incomplete**, not passed.
- Installed and extracted-package startup/restart, bounded shutdown and scripted
  loopback acceptance passed. Source/build/extracted executable hashes agree:
  `6b0967fea9b9811f257663e99f52b7853f15aa07d69283b83f58facbf9aca4c6`.
  All **355 MIB/PIB files** match. Release-tree and archive policy checks passed.
- Linux Debug/Release/ASAN build logs contain **zero compiler-warning lines**.
  Existing baseline native Windows/macOS warnings remain separately recorded below.
- An installed loopback workflow exceeded its initial 120-second deadline under
  build load; it passed at scale 2 in 137.051 seconds. An unmodified baseline
  passed the same workflow in 139.177 seconds under the same load. This is
  recorded as a deadline/load limitation, not a demonstrated timing flake.
  A partial Debug run and an initial broad Release build were deliberately
  interrupted; their logs are retained separately from successful final runs.
- The recovery audit reran `git diff --check`, verified LF endings and local
  Markdown targets, and compared **422 protected MIB/PIB files** plus four parser/
  scanner sources against baseline. All match. **1,272 personal settings/MIB
  files** remain unchanged. The installed executable's `ldd` check was repeated
  and reports no missing libraries.

This is a preserved, substantially validated development checkpoint. The full
ASAN tolerance pass, final document reinstall/repack, current native CI and owner
acceptance remain open. The installed/archive documents predate this recovery
report; their binaries and prior validation remain intact. No desktop GUI was
launched and no real SNMP device was contacted. The recovery task touches 36
project files including its new handoff; no file-scope guardrail was triggered.

## Platform evidence and remaining limits

Before these local changes, [CI for `67c5ff9f`](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46004297946)
passed on Linux, Windows and macOS on 2026-11-27: **76/76 tests per platform**,
five libsmi goldens each, Release staging and extracted-archive checks. CI
excludes launch-smoke. This clears the old timing-race blocker; it is not native
CI evidence for the uncommitted follow-ups in this report. CI uses Qt 6.10.3;
the local system uses Qt 6.11.2.

The original CI Linux build had zero compiler warnings. Windows retained pointer
conversion warnings in generated SPPI grammar actions and an SDK DLL-linkage
warning; macOS retained legacy parser/deprecation warnings. The generated SPPI
actions store a 32-bit numeric identifier in a pointer slot, rather than casting
an allocated pointer down to 32 bits. These casts remain unchanged; generated
parser/scanner cleanup needs its own compatibility review. Other macOS warnings,
the SNMP++ unsigned time-window calculation and extreme scope-ID presentation
remain separate maintenance concerns.

The public RC2 assets were audited separately from the newer CI artifacts.
All three published archives lack the current policy's Qt LGPL/GPL text files
and the Qt section of NOTICE.md; macOS also lacks the Qt SPDX inventories.
Windows/Linux RC2 have six Base/SVG inventories. The downloaded November 27 CI
archives include the corrected notices/texts and all six inventories. Their
hashes and file inventories are retained separately. Publishing corrected
packages is an owner action; no public asset was changed, and this is an
engineering inventory finding rather than a legal-compliance determination.

Direct policy-branch checks passed for Linux, Windows and Darwin layouts,
including rejection of a missing platform executable and, where Qt is bundled,
a missing SVG inventory. These use inert fixtures, not native binaries. The
first fixture invocation did not propagate its platform override to child
verifiers; the final checks set the platform in the verifier's own interpreter.
The macOS negative probe initially needed whitespace normalization for a wrapped
diagnostic filename; the corrected probe preserves the same missing-file check.

The SDK conversion check follows [Microsoft's native socket API](https://learn.microsoft.com/en-us/windows/win32/api/ws2tcpip/nf-ws2tcpip-inet_pton)
and [CMake symbol/link checks](https://cmake.org/cmake/help/v3.26/module/CheckCXXSymbolExists.html).
No Windows/macOS build is performed locally. Broad ASAN invalid-access checks
disable leak detection because scanner token/range-list leaks remain. Strict
isolated ownership checks keep leak detection enabled and do not establish a
leak-free whole application.

Remaining owner work: native packaged desktop behavior (themes, fonts/scaling,
keyboard, window size, deployment), actual password-prompt UX, specifically
authorized SNMPv3/notification lab acceptance, naming clearance, and release
label/commit/push/merge/tag/publication decisions. The selected distribution
remains unsigned/free and English only. Deferred features are not GA blockers.

## Artifacts

- Debug build: `/home/synoptics/src/snmpb-next/build-linux-debug`
- ASAN build: `/home/synoptics/src/snmpb-next/build-linux-asan`
- Release build: `/home/synoptics/src/snmpb-next/build-linux-release`
- Verified persistent install: `/home/synoptics/mib-navigator-validation/release-readiness-2026-11-28`
- Verified executable: `/home/synoptics/mib-navigator-validation/release-readiness-2026-11-28/bin/mib-navigator`
- Evidence: `/home/synoptics/mib-navigator-validation/release-readiness-2026-11-28-evidence`

Source baseline hashes and all run logs are retained in the evidence directory.
The recovery handoff records the verified NAS copies and remaining steps.
Personal settings and MIB collections are not used as fixtures.

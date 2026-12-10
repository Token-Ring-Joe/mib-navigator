# Release-readiness validation

## 1.0.0 manual-review candidate — 2026-12-09

The candidate includes offline F1 help, Grid/Bindings/Text presentations of
captured responses, and the shared Inspector, Operations, Log, and Problems
panel. The public downloads remain at RC2.

[November 30 native CI](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46446648767)
passed on Linux, Windows, and macOS at `ac7e6dfb`, the offline-help checkpoint.
The Results and panel changes after that checkpoint need their own Windows and
macOS CI verification. Physical desktop acceptance comes next. Any further
SNMPv3 and notification lab checks need separate target authorization.

The December 1 Linux preflight passed 86 release checks across the initial run
and an isolated UI-matrix rerun, 27 isolated application scenarios, and all five
libsmi golden diagnostics. Its package passed install-tree, extracted startup,
restart, and loopback Query Problems checks. The later documentation refresh
retains the same code and test sources. Broad parser leak checking still reports
3,341 bytes in 79 legacy allocations.

The December 9 run passed all 87 Debug tests in a single offscreen CTest run,
including the 27 tolerance and loopback scenarios and all five libsmi goldens.
It reused the existing Debug binaries because the application and test source
bytes matched the December 1 preflight. A fresh Linux Release build passed
install-tree checks, offline help inspection, shared-library resolution,
headless startup and restart, and the controlled startup-failure workflow.

## Earlier five-item follow-up — completed 2026-11-29

The owner selected the five easiest autonomous follow-ups. The tested runtime is
`88647fa082b21f5601015d12336df88999d8e5a3` on `modernize/qt6-cmake`;
subsequent documentation edits do not change that runtime. Labels remain
1.0.0-rc2. No merge, tag, public release, normal desktop GUI launch or real-device
SNMP test was performed in this batch.

| Follow-up | Result |
| --- | --- |
| Unpublished release handoff | Three native archives, hashes/manifests, draft notes and owner checklist prepared; nothing published |
| Restore launch smoke in CI | Complete deterministic suite now includes the real application launch test |
| Test extracted native archives | Startup/restart, persistence, helper mode and controlled startup failure run against the extracted executable |
| Expand UI acceptance | Real shortcut events, Tab/Shift+Tab, themes, compact windows/dialogs and 125%/150%/200% device ratios; enlarged-font case and native screenshots retained |
| Remove password UI freeze | Cancellable private-pipe key calculation, progress feedback, safe publication and fast ordinary protected saves |

### Behavior, architecture and defects fixed

Credential services, repository rollback and file commits stay on the UI thread.
A child process of the same executable computes only PBKDF2; it receives no vault
path. Passwords/keys travel through private pipes, outside arguments, environment,
files and diagnostics. Publication checks the operation, password fingerprint,
in-memory revision and exact vault bytes. Cancel, parent destruction and shutdown
kill the calculation without publishing later. No model index or parser pointer
crosses the boundary, and MIB/Environment ownership is unchanged.

The format, AES/HMAC construction and 600,000-round default are unchanged. While
unlocked, the vault reuses its derived key/salt with a fresh random IV per save;
create/password change use a new salt. Lock/destruction clears the session key.
This also removes repeated derivation during the two repository rewrites on Turn on.
An externally changed vault refuses an ordinary save.

Validation exposed and fixed long-UTF-8/partial-pipe compatibility, a package-test
path-alias bypass, and stale widget access when an unlock-completion callback
closes its owner. The alias and completion regressions reproduce before their
fixes. The lifetime case fails under ASAN before the guarded recheck and passes
afterward. An independent legacy-envelope vector still unlocks byte-for-byte.
See [credential protection](credential-protection-design.md).

### Validation and limits

- Complete Linux Debug deterministic suite: **83/83 passed**, 1,540.002 seconds,
  timeout scale 2; **27 tolerance/loopback scenarios** and **5/5 libsmi goldens**.
- [Native CI 46322665854](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46322665854)
  for `88647fa0` passes **83/83 on Linux, Windows and macOS**, five goldens each,
  Release staging, archive verification and extracted-package startup/restart.
  Native timeout scale is 1. All three archive inventories, document targets,
  Qt notices/inventories and private-file checks pass; Windows imports close
  over the packaged Qt/MSVC DLLs and the five compiler-runtime DLLs are x64.
- Corrected Release focused checks: **15/15 passed** at timeout scale 1, including
  **5/5 libsmi goldens**, full startup/restart and the scaled UI matrix.
- Strict credential ASAN: **3/3 passed**, leak detection enabled. The corrected
  application ASAN startup/restart also passes with leak detection disabled for
  previously documented parser/application leaks. This does not claim a leak-free app.
- Production-strength password calculation keeps timers running. Strict ASAN
  measured 14/31 ms maximum heartbeat gaps in the measured derivations and
  7/10 ms Cancel/parent-destruction return. The accepted 50,000,000-round case is
  cancelled promptly; password strength was not reduced.
- Fresh installed/extracted startup/restart, bounded shutdown and a scripted
  loopback table workflow pass. Build/install/extracted executable bytes match:
  `6c567c31a1e4232e96a396360b6884045d70d03a701ba389ffb415f175d5ddb8`.
  All **355 bundled MIB/PIB files** match source; **ldd has no missing libraries**.
- A private Xvfb run of the full application passes protected startup with a
  wrong password and retry, credential restoration, Automatic Profile readiness,
  keyboard/mouse tree selection, the synthetic OID/Inspector and normal File > Exit.
  Its 356-file Library includes 355 standards and one synthetic product file;
  vault bytes remain unchanged. Password submission returns in about 21 ms.
  One complete accessibility-tree poll after unlocking took 756 ms; that includes
  traversal/RPC overhead and is not a measurement of a UI stall. The heartbeat
  figures above measure password-calculation responsiveness. Qt offscreen did not export an accessibility
  tree, so this added workflow used a private virtual X11 display.
- The 2,084-file source baseline is hashed and reviewed: 18 existing files
  changed and eight were added. All tracked MIB/parser data is unchanged;
  **1,418 personal files** are unchanged, with no additions. `git diff --check`
  and LF checks pass.
- Compiler warnings remain **Linux 0, Windows 2, macOS 32**, matching the prior
  native checkpoint; the generated-parser and legacy/macOS warnings were not
  suppressed. Windows also reports unused `CMAKE_BUILD_TYPE` with its multi-config
  generator (Release is selected explicitly) and optional dxcompiler/dxil deployment
  warnings. Offscreen size-hint and AT-SPI GetApplicationBusAddress limitations
  remain visible. No unresolved test failure, flake or deadline failure remains.

The first full Debug attempt was intentionally interrupted after 73 passes to
rebuild/restart after the newly reproduced lifetime defect. Its replacement is
reported above. The superseded native run was cancelled for the same fix; these
were agent-directed restarts, not flakes. Synthetic transports/loopback were used;
normal desktop input, RDP and native Follow System integration remain unproven.
Linux local builds use system Qt 6.11.2; native CI uses Qt 6.10.3. Windows/macOS
runtime verification comes from native CI, not execution on this VM.

### Current artifacts and remaining owner acceptance

- Debug build: `/home/synoptics/src/snmpb-next/build-linux-debug`
- ASAN build: `/home/synoptics/src/snmpb-next/build-linux-asan`
- Release build: `/home/synoptics/src/snmpb-next/build-linux-release`
- Stable install: `/home/synoptics/mib-navigator-validation/release-five-2026-11-29/install`
- Executable: `/home/synoptics/mib-navigator-validation/release-five-2026-11-29/install/bin/mib-navigator`
- Unpublished handoff: `/home/synoptics/mib-navigator-validation/release-five-2026-11-29/handoff-88647fa0`
- Evidence: `/home/synoptics/mib-navigator-validation/release-five-2026-11-29/evidence`
- Verified private NAS recovery: `/mnt/nas/Work/Private/MIB-Navigator-Recovery/release-five-2026-11-29/completion`

The implementation is ready for manual UX validation. Minimum Linux check: start
`/home/synoptics/mib-navigator-validation/release-five-2026-11-29/review-password-ui.sh`,
try a wrong password, then the disposable password `Review-only-2026`; restart
and try Cancel. Confirm that progress and retry feel clear. This launcher uses a synthetic MIB
Profile/credential and separate settings/data/cache; it was prepared and
independently reopened without launching a desktop window.

Native physical desktop/font/scaling/input/Follow System acceptance, separately
authorized device-specific SNMPv3/notification lab tests, naming clearance and
version/merge/tag/publication decisions remain. Residual legacy parser leaks and
warnings remain separate work. The handoff contains byte-exact native CI archives
plus the completed validation record; embedded archive checkpoint reports predate
that final result. Current source documentation is included separately.

The batch modifies **26 project files (18 existing, eight new)**. No 50-file
scope guardrail, unexpected expansion or generated `manual-validation/` change
occurred. Git history and the recovery locator are updated; the final NAS receipt
records verified history/source/install/handoff/evidence copies. Only the five
selected follow-ups were implemented; other deferred work remains separate.

## Earlier readiness and desktop checkpoints — retained evidence

The owner requested autonomous release-readiness work, emergency preservation
because of suspected ESXi instability, then completion of the remaining headless
checks. The tested code checkpoint is `54c138684e5e5a7cb0557e129bc289275f63c02a`
on `modernize/qt6-cmake`. Later documentation updates do not change its runtime.
The version remains 1.0.0-rc2; no merge, tag or public release was made. The
automated pass did not launch a desktop GUI. The owner subsequently said
"Proceed" to the proposed desktop check; that Linux session is recorded below.
No real SNMP device was contacted.

### Implemented behavior and defects fixed

The preserved readiness changes retain full pointer addresses in the libsmi
fallback formatter on Windows LLP64, select SDK socket conversion declarations
without conflicting DLL imports, explain exact-file dependency providers, isolate
startup-close test collections, test the real bounded parser shutdown/save path,
and reject credential vaults or missing Qt Base/SVG inventories in packages.
Parser/scanner sources and historical expected diagnostics were not regenerated.

The autonomous follow-up found and fixed two additional deployment defects:

- The validation guide linked to a recovery handoff that install rules omitted.
  The handoff is now installed. Release verification checks local file targets
  in top-level Markdown guides; a negative regression removes a secondary
  linked file after valid links, anchors and external URLs. The regression
  reproduced acceptance before the fix and rejects it afterward.
- The Windows executable and Qt Core/Gui imported five MSVC runtime DLLs absent
  from the recovery archive. CI runners already had those libraries, masking
  the missing package dependencies. CMake now discovers release redistributables
  from the configured Visual Studio toolchain and installs them beside the app.
  Qt owns Qt deployment; CMake owns compiler-runtime deployment. The policy
  rejects omission of each of the five observed imports. Final native archives
  include the runtime; the import/architecture audit is retained with evidence.
  Published RC2 predates this fix; its getting-started guidance includes the
  Microsoft x64 Redistributable prerequisite if a runtime DLL is missing.

Runtime discovery follows [CMake's supported module](https://cmake.org/cmake/help/latest/module/InstallRequiredSystemLibraries.html)
and [Microsoft's redistribution guidance](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files).
Compiler directories and minor versions are not hard-coded.

### Validation results

- **Complete Linux Debug suite: 79/79 passed**, 1,736.47 seconds, including all
  **27 tolerance scenarios** and **5/5 libsmi goldens**. Local timeout scale 2.
- **Full ASAN tolerance workflow: 1/1 passed**, covering all **27 scenarios**,
  2,648.80 seconds, scale 3, `detect_leaks=0:halt_on_error=1`. The previously
  interrupted run is now closed by a completed JSON/XML record and detailed log.
- **Release focused: 8/8 passed**, including strengthened package policy, pointer
  formatting, numeric IPv4/IPv6 round trips and all five goldens. Earlier retained
  readiness checks also passed 16/16 Debug focused and 19/19 Release focused.
- The unchanged runtime implementation retains **11/11 strict ASAN checks** with
  leak detection on and **13/13 ASAN startup/shutdown/golden checks** with leak
  detection off from the preceding pass. This is not a claim of a leak-free app.
- [Native CI for `54c13868`](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46213654086)
  passed on **Linux, Windows and macOS: 78/78 each**, five goldens each, Release
  staging, archive creation and extracted-tree verification. CI excludes
  launch-smoke; local full-suite and installed/extracted smoke cover it. The
  earlier recovery and guide-fix native runs also passed. CI timeout scale is 1.
- Fresh installed and extracted Linux builds passed startup/restart, disabled
  transport handling, bounded shutdown/late-save/log flush and scripted loopback
  SNMP workflows. These are application workflows, not helper-only tests.
- Installed/build/extracted executable bytes match:
  `b4b89fa1609d82f74d10866b378733f223d4fda7c16210bf7ff30414c93505e1`.
  All **355 installed MIB/PIB files** match source/build bytes. `ldd` reports
  **no missing libraries**. Final documentation is reinstalled and repackaged
  after this report update; runtime bytes remain the tested checkpoint above.
- All three downloaded native archives pass byte inventories, document-target,
  private-file and Qt notice/inventory checks. Windows PE imports are checked
  against packaged Qt/MSVC DLLs; runtime DLLs have x64 architecture. These static
  audits supplement native CI and do not replace desktop acceptance.
- Linux/Windows/Darwin policy fixtures accept complete trees and reject missing
  executables, linked guides and required MSVC runtime DLLs. Fixture platform
  branches are not native binary execution.
- The final source audit compares the 2,029-file implementation freeze,
  **422 protected MIB/PIB files** plus four parser/scanner sources, and **1,272
  personal settings/MIB files**. Only the reviewed packaging/notice changes
  differ from the prior implementation; protected and personal files match.
  `git diff --check`, LF endings and source Markdown targets pass.

The follow-up spans **12 project files** from the recovery checkpoint. No
file-scope guardrail triggered, unexpected scope expansion occurred, or generated
repository `manual-validation/` output was changed.

### Architecture and remaining limitations

Library provider/dependency knowledge, Automatic/Custom membership, selected
Profile plans, immutable Environments and serialized libsmi ownership are
unchanged. No second MIB authority, persistence schema, long-lived parser pointer
or saved Qt index is introduced. Compiler-runtime deployment now has one explicit
owner instead of relying on a Qt deployment probe that could silently omit it.
Third-party targets remain independent. No deferred feature was reopened.

Editor Verify still restores the live parser with an uncached parse. First-load
and planning performance, residual generated-scanner/range-list leaks and true
parser cancellation remain separate work. Shutdown retains its five-second
bound. Broad ASAN checks disable leak detection for those documented residuals;
strict isolated checks retain it.

Local build logs contain **zero compiler warnings**. Current CI retains **two
Windows generated-parser integer-to-pointer warnings** and **32 macOS compiler
warnings** (legacy parser declarations/switches, deprecated formatting, unsigned
absolute value). The old SDK DLL-linkage warning is absent. Qt Windows deployment
still reports missing `dxcompiler.dll`/`dxil.dll`; `D3Dcompiler_47.dll` is bundled.
CI action Node deprecations and configuration/deployment messages are inventoried
separately from compiler warnings. Nothing was hidden by disabling warning flags.
Local Qt is 6.11.2; CI uses 6.10.3. Native desktop graphics/scaling acceptance is
still required on the actual packages.

The earlier installed loopback attempt exceeded its initial 120-second deadline
under build load; it passed at scale 2 in 137.051 seconds, while an unmodified
baseline took 139.177 seconds under the same load. This remains a deadline/load
limitation, not a demonstrated timing flake. The completed follow-up had no
unexpected test failures or timeouts; deliberate negative policy probes are
retained separately. Empty-profile smoke failure markers are expected by the
harness, which checks their empty/partial Environment reports independently.

Published RC2 downloads still lack the current policy's Qt licence texts/NOTICE
section; macOS RC2 also lacks SPDX inventories. Corrected development archives
and local notice-only repair candidates exist. No public asset was changed.
Publishing corrected releases remains an owner decision. This is an engineering
inventory, not a legal-compliance or naming-clearance determination.

### Owner-authorized Linux desktop check — 2026-11-29

The installed, unchanged `54c13868` runtime was opened on the active GNOME
desktop using Qt xcb/XWayland. Configuration, application data, cache, a synthetic
`DESKTOP-QA-MIB` collection and a disposable saved community credential were
isolated under `/home/synoptics/mib-navigator-validation/desktop-acceptance-2026-11-29`.
No personal credential store was copied or edited, and no SNMP request was sent.

Fourteen scenario checks passed: startup Ready; Automatic Profile discovery and
selection; collection search; tree Find/Find Next and Inspector metadata;
window resize; Light/Dark/Follow System themes; enabling password protection;
protected-startup prompting; cancel-and-remain-locked; wrong-password refusal
and retry; correct unlock with enabled masked secret fields; protected restart
with the selected Profile restored; and clean exit/personal-state isolation.
The Inspector showed the expected module, OID `1.3.6.1.4.1.64997.1`, enum values,
read-only access, current status and description. At 1320 by 900 the expanded
synthetic branch and Inspector were readable. The default smaller window was
also inspected; deep branches need more tree-pane width.

**New UX limitation:** production-strength password checks synchronously pause
this VM's UI for about five seconds: wrong password **5.033 s**, correct retry
**4.885 s**, protected startup through Ready **7.391 s**. The vault stays at
**600,000 rounds**. A separate read-only comparison of the current Qt derivation
and the already-vendored LibTomCrypt implementation produced identical 64-byte
keys at that setting (5.042 s versus 3.355 s), but would still block the UI.
No cryptographic implementation, work factor, persistence schema or application
code was changed during this desktop check. Responsive progress/asynchronous
password work remains a separate UX improvement; these functional results do
not approve the pause as final release UX.

AT-SPI actions and popup navigation were used to drive the real desktop widgets.
Some modal calls and calls made during key derivation exceeded the accessibility
client deadline; the resulting dialogs/state were inspected after completion.
The toolkit also reports its unsupported GetApplicationBusAddress call. Direct
synthetic typing was unreliable under Wayland, so physical keyboard/mouse/RDP,
high-DPI and native Windows/macOS desktop acceptance are not established by this
session. This limitation was not classified as an application crash or flake.

The test process was closed normally. A fresh before/after audit confirms all
**1,418 personal settings, collection and application-data files** are unchanged.
Evidence, screenshots, timings and the disposable fixture are under that task
directory; `evidence/desktop-validation.json` records the checks and limits.
A checksum-verified private NAS copy is recorded under
`/mnt/nas/Work/Private/MIB-Navigator-Recovery/desktop-acceptance-2026-11-29`.
This follow-up changes two documentation files only; no file-scope guardrail was triggered.

### Artifacts and owner acceptance

- Debug build: `/home/synoptics/src/snmpb-next/build-linux-debug`
- ASAN build: `/home/synoptics/src/snmpb-next/build-linux-asan`
- Successful Release build: `/home/synoptics/src/snmpb-next/build-linux-release`
- Stable install: `/home/synoptics/mib-navigator-validation/readiness-complete-2026-11-28`
- Executable: `/home/synoptics/mib-navigator-validation/readiness-complete-2026-11-28/bin/mib-navigator`
- Linux package/extraction and final native packages/evidence:
  `/home/synoptics/mib-navigator-validation/readiness-completion-2026-11-28-evidence`
- Refreshed private NAS recovery copy:
  `/mnt/nas/Work/Private/MIB-Navigator-Recovery/readiness-completion-2026-11-28`
- Original emergency backup remains intact; see [the recovery record](recovery-checkpoint-2026-11-28.md).

Automatable readiness work and the basic isolated Linux desktop checks above
are complete. Remaining acceptance covers the password-check UI pause, physical
keyboard/mouse/RDP and high-DPI behavior, native Windows/macOS desktops,
separately authorized SNMPv3/notification lab acceptance, naming clearance and
version/merge/tag/publication decisions. Unsigned/free distribution and English-only language remain
the chosen direction. No further autonomous feature work is implied.

# Release-readiness validation — completed 2026-11-29

The owner requested autonomous release-readiness work, emergency preservation
because of suspected ESXi instability, then completion of the remaining headless
checks. The tested code checkpoint is `54c138684e5e5a7cb0557e129bc289275f63c02a`
on `modernize/qt6-cmake`. Later documentation updates do not change its runtime.
The version remains 1.0.0-rc2; no merge, tag or public release was made. The
automated pass did not launch a desktop GUI. The owner subsequently said
"Proceed" to the proposed desktop check; that Linux session is recorded below.
No real SNMP device was contacted.

## Implemented behavior and defects fixed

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

## Validation results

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

## Architecture and remaining limitations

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

## Owner-authorized Linux desktop check — 2026-11-29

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

## Artifacts and owner acceptance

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

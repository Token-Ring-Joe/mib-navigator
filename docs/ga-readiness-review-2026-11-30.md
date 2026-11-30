# MIB Navigator 1.0.0 GA readiness review

Date: 2026-11-30

This review covers the ten autonomous maintenance and release items completed after
runtime `88647fa0`. The local source label is `1.0.0`. No GA tag or GitHub Release
has been created.

## Ten-item review

| Item | Result | Remaining work |
| --- | --- | --- |
| 1. Unpublished release handoff | Native archives, inventories, hashes and release workflow were prepared and previously validated. | Regenerate native archives from this GA commit in CI. |
| 2. Complete launch smoke in CI | The real application launch workflow is part of the deterministic suite and native CI. | Run it on this GA commit. |
| 3. Extracted native package acceptance | Extracted startup/restart, persistence, helper and controlled-failure workflows are automated. The current Linux GA archive passes. | Run the current Windows and macOS archives in native CI. |
| 4. Expanded UI acceptance | Keyboard, focus, compact layouts, themes and 125/150/200 percent scaling are automated. | Physical Windows/macOS desktop integration and Follow System remain owner acceptance. |
| 5. Responsive credential protection | Password calculation is cancellable and runs outside the UI thread. Protected save compatibility and rollback tests pass. | No engineering defect remains in this item. |
| 6. Native compiler warnings | Pointer-width, signedness and deprecated formatting fixes are implemented without suppressing warnings. The complete GCC builds and affected Clang targets are clean locally. | Current Windows/macOS compiler results require native CI. |
| 7. Abrupt-exit persistence recovery | Protected credential deletion retains old secrets until metadata commits, then prunes them. Query Macro and Watch stale-lock recovery is tested through real abrupt exit and restart. | A crash may leave encrypted unreferenced secrets until the next successful save. They remain inaccessible and are pruned on that save. |
| 8. Startup/Profile planning performance | Resolver indexing and reuse of the asynchronously prepared Profile plan remove duplicate UI-thread planning. The 1,000-root benchmark improved from 2.14 to 1.38 seconds median, with identical authority hashes. | Performance varies with host load. No correctness limitation is known. |
| 9. Editor Verify full Profile reparse | Verify now uses a temporary serialized libsmi context. The active Query Environment stays published, and a profile selected during Verify is still applied. | Library changes queued during Verify deliberately rebuild the active Profile after discovery. |
| 10. Parser leak reduction | Search-path replacement, type-name ownership and rejected range-list leaks are fixed. Six representative MIBs and a 12-cycle malformed-range stress case pass LeakSanitizer cleanly. | The broader malformed/PIB validation fixture still reports 3,341 bytes in 79 legacy parser allocations. Full-app leak checks retain the documented parser exception. |

## Exact local GA validation

- Complete Debug deterministic suite passed 84/84 in 1,528.52 seconds.
- All 27 tolerance scenarios and all five libsmi golden diagnostics passed.
- Release focused validation passed 16/16, including launch smoke, scaled UI,
  credential protection, persistence recovery and package policy.
- Strict credential AddressSanitizer passed 3/3 with leak detection enabled.
- Editor/Library AddressSanitizer passed with invalid-access detection enabled and
  documented legacy parser leak detection disabled.
- The installed Release tree, extracted archive startup/restart and controlled
  transport-failure workflow passed.
- The installed executable is byte-identical to the Release build and `ldd` reports
  no missing libraries.
- All 333 MIBs and 22 PIBs in the installed tree match their source bytes. All 1,418
  personal MIB files match the pre-work baseline.
- The affected Clang targets, application/MIB tests and all five libsmi goldens pass.
- `git diff --check` passes. No MIB source file changed.

The first complete 1.0.0 suite found one fixture-only failure because the package
policy test retained its previous `1.0.0-rc2` directory. The fixture now resets its
isolated directory before creating the current label, and it passes in Debug and
Release. The complete replacement suite is the result reported above.

## Work remaining before publication

1. Commit and push the GA candidate, then require green Linux, Windows and macOS CI
   for the exact commit and inspect all three archive inventories.
2. Complete the owner's naming/trademark decision and physical desktop acceptance.
3. Decide whether the existing controlled real-device SNMPv3 and notification
   evidence is sufficient for GA. Any new device test requires explicit target
   authorization.
4. Review the documented residual parser allocations and unsigned-package warnings
   as accepted GA limitations.
5. After the exact commit passes the release gates, create tag `v1.0.0`. The existing
   workflow will build all platforms and publish the GitHub Release only after the
   native jobs pass.

## Final autonomous audit

Exact commit `694fddaa3e6ff8e0f4a3a577c9c633c8522614bb` passed the complete
Ubuntu/GCC, Windows/MSVC and macOS/Clang workflow. Each native job completed its
deterministic suite, install-tree policy, archive extraction, packaged startup and
restart, and artifact upload. The first macOS attempt exposed a repeatable harness
deadline: the comprehensive empty-profile launch workflow completed its core result
but could exceed 90 seconds on a fresh runner. A bounded 120-second deadline passed
the isolated workflow, all 27 local Release tolerance scenarios, and the replacement
three-platform CI run.

The three native archives were downloaded and independently inventoried: Linux has
406 entries, Windows 476, and macOS 849. The inventory audit found no credential,
vault, settings, cache, environment, CMake build-tree, object, static-library, or PDB
content. Their local SHA-256 values are retained with the validation artifacts.

## Local artifacts

- Debug build: `/home/synoptics/src/snmpb-next/build-linux-debug`
- Release build: `/home/synoptics/src/snmpb-next/build-linux-release`
- Install tree: `/home/synoptics/mib-navigator-validation/ga-1.0.0/install`
- Executable: `/home/synoptics/mib-navigator-validation/ga-1.0.0/install/bin/mib-navigator`
- Linux archive: `/home/synoptics/mib-navigator-validation/ga-1.0.0/packages/MIB-Navigator-1.0.0-linux-x86_64.tar.gz`
- Validation evidence: `/home/synoptics/mib-navigator-validation/verify-and-parser`

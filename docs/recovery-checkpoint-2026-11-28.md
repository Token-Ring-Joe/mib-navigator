# Recovery checkpoint — November 28, 2026 (America/Chicago)

The owner reported suspected ESXi instability and requested an immediate project
state audit and updates to Git and other sources before further unfinished work.
The project working copy is `/home/synoptics/src/snmpb-next`, branch
`modernize/qt6-cmake`; the archival NAS working tree was not used or modified.
The checkpoint starts from `67c5ff9f6aeae95423e0cb7323cf83d732a2c81a`.

## Preserved state

Thirty-five existing changed/new files belong to the current step 20
release-readiness pass. This handoff adds one file, for 36 project files total.
No scope guardrail triggered; no generated `manual-validation/` output changed.
The commit preserves those changes as development work, not a release promotion.
No feature work was started during the emergency preservation pass.

Before Git writes, a source archive (tracked files plus nonignored untracked
files), binary working-tree patch, Git status and full Git history bundle were
copied to the private NAS recovery directory and SHA-256 verified:

- NAS: `/mnt/nas/Work/Private/MIB-Navigator-Recovery/20261129T011200Z`
- Local: `/home/synoptics/mib-navigator-validation/emergency-checkpoint-20261129T011200Z`
- Source/history checksums: `manifest.json` in those directories.
- Evidence/install archive: `validation-evidence-and-install.tar.gz`, with its
  independent `validation-backup.json` checksum record. Verify that record and
  archive before relying on that second backup.

The UTC directory date is November 29; the user-local date is November 28.
The original snapshot precedes this documentation update. Git on origin and nas
holds the later checkpoint; the post-commit receipt in the recovery directory
records exact branch hashes. Restore into a new directory, never over user work.
`git clone history.bundle <new-directory>` restores historical Git state; extract
`source-working-tree.tar.gz` into that clone to recover the precommit working
files, including untracked sources. Preserve the original archives.

## Completion update — 2026-11-29

The owner subsequently authorized remaining autonomous work. The completed
ASAN tolerance pass covers all 27 scenarios, the fresh Debug suite passes 79/79,
and code checkpoint `54c13868` passes native CI 78/78 on all three platforms.
Missing guide installation and missing Windows MSVC runtime deployment were
found and fixed. Fresh installed/extracted Linux workflows, native package
inventories and `ldd` pass. Final documentation and evidence are refreshed in
`/mnt/nas/Work/Private/MIB-Navigator-Recovery/readiness-completion-2026-11-28`.
The latest stable executable is
`/home/synoptics/mib-navigator-validation/readiness-complete-2026-11-28/bin/mib-navigator`.
See [the completed validation record](release-readiness-validation.md) for
warnings, exact paths and remaining owner desktop/lab/release acceptance.
The original snapshot and receipt described above remain unchanged.

## Audit and remaining work at the original recovery checkpoint

[Release-readiness validation](release-readiness-validation.md) records the
verified evidence: Debug 79/79, Release focused 19/19, ASAN strict 11/11, ASAN
workflows 13/13, five goldens, installed/extracted runtime checks and `ldd`.
Implementation freeze, source MIB/parser bytes and personal files match baseline.
No source change was necessary during this audit. Existing fixes cover pointer
formatting, Windows socket declarations, dependency tooltips and test/package
isolation. MIB authority and persistence ownership are unchanged.

The previous progress record contains stale queued-session IDs and pending
entries for work that actually completed. No validator remains running. Resume
from evidence files, not those session IDs or the old pending list:

1. Rerun the incomplete full ASAN tolerance pass with timeout scale 3 and
   `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1`. Its previous log has no completion
   record. Investigate failures before declaring success; strict isolated checks
   separately retain leak detection.
2. Refresh installed documentation and recreate/extract/verify the Linux archive;
   the preserved install predates this final recovery documentation. Record new
   hashes and copy the refreshed evidence to the NAS.
3. Check the native GitHub Actions run for the pushed development checkpoint.
   Earlier three-platform success applies only to `67c5ff9f`; Linux results do
   not establish current Windows/macOS success.
4. Complete native desktop/password-prompt UX and separately authorized SNMPv3/
   notification acceptance. Do not launch the desktop GUI or contact real devices
   without the applicable owner instruction.
5. Naming clearance, version promotion, merge/tag/publication and correction of
   published RC2 notice omissions remain separate owner decisions. The local
   notice-only repair candidates and their manifests are backed up as evidence;
   no public release assets were changed. Deferred features remain deferred.

Latest successful Release build: `/home/synoptics/src/snmpb-next/build-linux-release`.
Verified install: `/home/synoptics/mib-navigator-validation/release-readiness-2026-11-28`.
Executable: `/home/synoptics/mib-navigator-validation/release-readiness-2026-11-28/bin/mib-navigator`.
Install dependency check passed. No new manual validation is requested while
infrastructure stability is uncertain. The suspected hypervisor failure has not
been diagnosed by this project audit.

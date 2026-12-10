# Outstanding work after owner approval — 2026-11-07

**Current release scope (2026-12-09):** The 1.0.0 candidate includes packaged
offline help, Grid/Bindings/Text Results, and the shared Inspector, Operations,
Log, and Problems panel. The [redesign plan](redesign-plan.md) describes the
current layout. RC2 is still the latest public release. Native CI for the
Results and panel changes, desktop acceptance, any remaining authorized lab
checks, and the owner's naming and publication decisions remain open. The
older milestones below retain their dated evidence.

**Current five-item follow-up (2026-11-29): completed at runtime `88647fa0`.**
The unpublished handoff, restored native launch smoke, extracted-package workflows,
scaled keyboard/theme checks and responsive/cancellable password work are implemented.
Complete Debug **83/83**, native Linux/Windows/macOS **83/83 each**, Release focused
**15/15**, strict credential ASAN **3/3** and five goldens pass. See
[the completed acceptance record and exact artifacts](release-readiness-validation.md).
The implementation is ready for manual UX validation; physical desktop/lab and
release-owner gates remain. The dated results below preserve earlier evidence.

Earlier autonomous completion **2026-11-29**: Debug **79/79**, full ASAN tolerance
**27/27 scenarios**, Release focused **8/8**, and native CI for `54c13868`
**78/78 on each platform** passed. Installed/extracted Linux workflows, current
native archive inventories, five goldens, source integrity and dependency checks
passed. Missing linked guides and Windows compiler-runtime packaging were fixed.
See [current validation and exact artifacts](release-readiness-validation.md).
Remaining gates are owner desktop/lab acceptance and release decisions.

**Linux desktop follow-up, 2026-11-29:** the owner authorized the proposed
check. Synthetic Profile browsing/Inspector, resize, themes and password-protection
startup/cancel/wrong-password/retry/unlock checks passed on the actual GNOME
session with isolated data. Personal files are unchanged. That session found a
five-second password UI pause. Runtime `88647fa0` moves the calculation off the UI
with progress and Cancel, retaining 600,000 rounds;
physical input/high-DPI, Windows/macOS desktop, lab and release acceptance remain.
See the desktop section of the current validation report.

Recovery audit: [November 28 preservation checkpoint](recovery-checkpoint-2026-11-28.md).
The owner authorized Git commit/push for preservation; release publication remains separate.

**Status as of 2026-11-28.** `v1.0.0-rc.1` and
`v1.0.0-rc.2` are published; Query Macros milestones 1–4 are implemented and
committed; the remaining work is GA readiness, not new features. The entries below
keep their original numbering. Where a later owner ruling or commit changed an
entry, the entry says so; items 26–30 hold the later rulings and findings. The
sections "Release work still outstanding" and "Maintenance and known limitations"
list what still blocks or follows GA; everything else is done or deferred.

The latest autonomous validation and persistent local artifact are recorded in
[release-readiness-validation.md](release-readiness-validation.md). Published
RC2 predates six development commits through `67c5ff9f`; its assets are not the
current source. That development checkpoint passed three-platform CI on
2026-11-27. Native CI for the completed code follow-up passed at `54c13868`; see the
current validation report above. Historical entries below retain
their dated evidence; they do not override this checkpoint.

The owner approved the accumulated work and authorized a local commit on
2026-11-07. This closes the finishing pass's owner-approval checkpoint; it does
not claim a new desktop test run, native-platform validation or real-device test.
The authoritative build order remains [redesign-plan.md](redesign-plan.md).
Completed/superseded entries in historical documents are not reopened here.
The later owner request to do five autonomous items authorizes the follow-up
marked implemented below; its latest evidence is [here](autonomous-five-validation.md).
The owner subsequently authorized the five maintenance/release items. Their
current evidence/status is [maintenance-five-validation.md](maintenance-five-validation.md).
After reviewing that status, the owner authorized Query Macros milestone 1.
See [its checkpoint and working notes](query-macros-milestone-1.md). This inventory
does not authorize a commit, push, tag or publication.

## Release work still outstanding

1. **Current cross-platform CI and packages (step 20).** After an authorized
   push, build/test/install/package/extract/verify this checkpoint on Linux,
   Windows and macOS. Current Linux Debug/ASAN/installed Release checks pass;
   current native runtime results pass on Windows and macOS as well. CI
   configuration
   uses Qt 6.10.3 while the VM uses 6.11.2; review that version difference and
   the native desktop integration limits when preparing the release. Launch smoke
   and extracted-package startup/restart are now included in native CI.
   **Update 2026-11-15:** CI runs on every push and builds all three platforms. Of the
   runs for the last five commits, the 2026-11-12 failures were a release-tree-policy
   fixture on Windows/macOS and a disk-cache test on Windows, both fixed by later commits.
   The newest run for `9166449` passed on `main` and failed on `modernize/qt6-cmake` in
   `snmpb.tolerance-scenarios` on Linux; the cause was a smoke-harness defect, fixed (item
   28). A green run of the fixed source on all three platforms is still needed before GA.
   **Update 2026-11-28:** the November 27 run for `67c5ff9f` passed **76/76** on
   each platform, all five libsmi goldens, staging and extracted-archive checks.
   [Run 46004297946](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46004297946).
   This closes the old smoke-harness CI failure. It excludes launch-smoke and
   predates the local readiness fixes. **Completion 2026-11-29:** run
   [46213654086](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46213654086)
   for `54c13868` passed 78/78 on Linux, Windows and macOS, five goldens per
   platform and staging/extracted-archive checks. The former native-CI gate is
   closed for this code checkpoint; desktop/lab and release-owner gates remain.
   **Latest 2026-11-29:** [run 46322665854](https://github.com/Token-Ring-Joe/mib-navigator/actions/runs/46322665854)
   for `88647fa0` passes **83/83 per platform**, now including launch smoke,
   the scaled UI matrix, credential password work and extracted-package startup/restart.
2. **Native desktop acceptance.** Check Windows/macOS deployment, themes/Follow
   System, fonts, scaling, keyboard/menu behavior and platform integration on
   the actual packaged builds. Earlier Linux visual approval is recorded; this
   batch uses offscreen/private virtual X11 automation. Physical desktop
   acceptance remains.
3. **Controlled real-device acceptance.** Complete any remaining RC lab matrix
   in [manual-real-device-acceptance.md](manual-real-device-acceptance.md),
   particularly SNMPv3 authentication/privacy/refusal and incoming notification
   behavior. Earlier table acceptance is historical evidence, not a new test of
   every current path. Requires separate device/test authorization; no scanning.
4. **Distribution preparation.** Confirm actual Qt/dependency inventories,
   notices and the chosen Qt distribution route; review release-owner naming/
   trademark responsibilities, translations, version/RC labeling and native
   artifacts. Decide whether signing/notarization is required (currently absent).
   Tagging, publishing and pushes to `origin` or `nas` require owner instruction.
   **Owner decision 2026-11-11: use the free options only.** Ship unsigned builds (no
   paid Windows or Apple signing, so SmartScreen and Gatekeeper warnings stay and are
   documented), plain archives from CI (zip on Windows, tar.gz on Linux and macOS), free
   hosting through GitHub Releases, and Qt under its free (LGPL) terms with dynamic
   linking and the notices already in NOTICE.md. Revisit signing only if the warnings
   become a real obstacle. Still to do: a release workflow that attaches the archives to
   a GitHub Release when a tag is pushed (the tag and the Release need owner
   instruction), the naming/trademark check, and version labels.
   **Update 2026-11-15:** the release workflow, the single-source version label
   (`cmake/ReleaseLabel.cmake`), the Qt/LGPL notices and the stable release notes are done
   (items 26–27). What remains is the owner's naming/trademark decision and, for GA, the
   label change, tag and Release, which need owner instruction.
   **Published-artifact audit 2026-11-28:** all three current RC2 downloads lack
   the Qt LGPL/GPL text files required by the current package policy and have no
   Qt section in NOTICE.md; the macOS RC2 also lacks Qt SPDX inventories. The
   newer November 27 CI archives contain those materials. Prepare the next
   native packages from the tested source and prioritize an owner-authorized
   corrected release. This audit does not change the existing public assets or
   make a legal-compliance determination. Exact archive hashes and inventories
   are in [the current validation evidence](release-readiness-validation.md).

## Planned features and refinements

5. **Query Macros v1 — closed.** All four milestones are implemented and shipped
   in `v1.0.0-rc.1`: offline definitions/editor; captured scalar/exact runs,
   grouped Results, Stop and logging; table groups with all/prompt/fixed rows;
   and legacy-dialog retirement. See [milestone 4](query-macros-milestone-4.md).
   Single-object SET stays. Watch expansion remains a separate deferred design.
6. **Global SNMPv3 context name — implemented 2026-11-07.** Preferences,
   persistence and captured UTF-8 request semantics are present. Per-query context
   is only a later possibility; see [follow-up validation](autonomous-five-validation.md).
7. **Watch persistence and interval editing — implemented 2026-11-07.**
   Definitions save without secrets/results, return paused after restart, and
   support selected-row interval edits. Port/context remain captured.
8. **Watch columns/tables.** **Deferred by the owner (2026-11-11, item 26).** Settle the
   all-instances/table design before work:
   discovery, polling, membership changes, persistence and presentation remain
   undecided. This is separate from Query Macros and retains captured endpoints.
9. **Broader MIB value checks — implemented in the maintenance batch.** Shared
   integer/octet hints, ASCII/UTF-8 warnings, qualified DisplayString/DateAndTime/
   RowStatus semantics, Counter64 constraints and undefined BITS are covered.
   Unsupported/zero-length/wide-numeric hint forms retain received presentation;
   arbitrary vendor DESCRIPTION semantics are not inferred. Further TC-specific
   rules remain incremental refinements. Tolerant MIB loading is unchanged.
10. **MIB Problems tools — implemented 2026-11-07.** Text/severity filtering,
    sorting and snapshot-based CSV copy/export are present.
11. **Logging refinements.** Watch polls are now recorded in the request Log, one entry
    per poll (item 26). Raw libsmi/SNMP++ diagnostic timestamp wrapping, redaction and
    shared file/UI delivery are implemented (2026-11-07). Full PDU/packet decoding
    is optional later, not an
    unimplemented requirement of the current request log.

## Maintenance and known limitations requiring separate work

12. **Residual parser leaks.** **Worked on 2026-11-19 (owner go-ahead; item 29): the safe
    part is done, and about 90% of what remains is generated-scanner token strings. The
    compiler warnings below are fixed (Release build: 0 warnings).** Earlier text follows.
    Diagnostic-message and application/UI ownership
    leaks were reduced by about 84% in the same headless workflow (92,179 to
    14,567 bytes). Unsuppressed residual stacks are historical scanner strings and
    pending nodes. Their compatibility-sensitive cleanup remains separate work;
    parser/scanner sources were not regenerated. Qt deprecations and known
    unchecked results were corrected, including fail-closed privilege dropping.
    The clean Release build still reports SNMP++ address/TimeTicks formatting
    warnings and a const-qualification warning in the generated libsmi parser.
    Valid protocol boundary checks pass under strict ASAN; the legacy LP64
    TimeTicks type-width assumption remains a separate vendor hardening concern.
    SNMP++ also renders the extreme unsigned IPv6 scope ID as signed in
    printable text. These warnings are retained, not suppressed. Exact final warning and sanitizer
    results are in the maintenance record.
    Broad ASAN still disables leak detection; isolated strict checks retain it.
    **Current clarification (2026-11-28):** the warning statements above describe
    the earlier maintenance checkpoint. The latest local Debug/Release/ASAN
    build logs have zero compiler warnings. Native parser/deprecation warnings
    are inventoried separately in the current validation report; no warnings
    were suppressed and no parser/scanner was regenerated.
13. **Credential protection at rest.** Implemented 2026-11-10 as an opt-in master
    password ([design](credential-protection-design.md)). Default is unchanged
    (secrets in the credential files); Credentials > "Password protection…" turns
    the encrypted vault on, off, changes the password, or unlocks. Still open:
    **Update 2026-11-29:** isolated Linux desktop startup, cancel-and-unlock,
    wrong-password/retry and masked-field restoration passed. Default password
    derivation pauses the UI for about five seconds on this VM; responsive
    progress/asynchronous work and broader physical-input/native acceptance
    remain. Also open: a later choice of OS-keychain or password-manager backends, which the
    `CredentialSecretStore` interface allows without further changes to the
    repositories. Known limits: the old plaintext may remain in free disk space or
    backups after protecting, and a legacy `usm_users.conf` is left untouched.
18a. **Window width on a real Windows desktop.** CI (2026-11-10) is green on all
    three platforms, but the GitHub Windows runner renders text much wider than
    Linux or macOS, so the smoke layout checks scale their 1024-px window and
    640-px Credentials limits by the measured font width (`SmokeFontWidthFactor`
    in `main.cpp`). Confirm on a real Windows machine with the normal system font
    that the window still shrinks to 1024 px. `SNMPB_SMOKE_FONT_SCALE` emulates
    wide fonts locally; `SNMPB_DUMP_MINWIDTH` lists the widest widgets.
14. **Same-username SNMPv3 notification variants.** Partly addressed 2026-11-11 (item 26):
    incoming notifications now try every saved variant of a user name. **Resolved for known
    devices 2026-11-19 (item 29): a credential may carry an optional Device engine ID that
    makes it exact for that sender.** For a device whose engine ID is not entered, the
    remaining limitation is: the first saved variant supplies the
    default until a successful query teaches a device's engine-specific keys.
    Credential security edits clear learned mappings. See
    [USM credential management](usm-credential-management-v2.md).
15. **Parser shutdown/cancellation.** **Bounded shutdown implemented 2026-11-19 (owner choice,
    item 29): quitting waits at most 5 seconds for a running parse, then exits. True
    cancellation inside libsmi remains deferred (owner, 2026-11-11, item 26).**
    Verification is asynchronous; an active parse is given the bounded shutdown
    interval before process exit. Cancellation within a parse still requires a
    separate compatibility-conscious design; no parser replacement is implied.
16. **MIB line-ending identity policy.** **Decided 2026-11-11 (item 26): identity stays raw
    SHA-256.** Original question: whether CRLF/LF-only differences
    should count as equivalent providers and how old pins/profiles migrate.
    Raw SHA-256 is currently authoritative. Never normalize user/source MIBs as
    a side effect of this decision.
    *Measured 2026-11-09 on a copy of the owner's Extreme collection (read-only):*
    61 modules have differing raw copies; **none** differ only by line endings, so
    an EOL-equivalence rule would change nothing there. Of the 38 differing modules
    whose newest copies share a LAST-UPDATED date (so the newest-revision rule cannot
    decide), 18 are identical once comments and whitespace are ignored and 20 differ
    in real content; 16 more modules are decided by the newest-revision rule and 7
    have an undated copy. Recommendation: keep raw SHA-256 for identity and pins; if
    those 18 become a nuisance, add a *comment/whitespace-insensitive* equivalence used
    only to classify conflicts (never for identity), computed with a proper SMI
    tokenizer that keeps quoted strings verbatim. No migration would be needed.
17. **Translations and remaining distribution review.** Current security,
    dependency, Library and architecture guidance has been reconciled; retired
    device/Graphs/Discovery/transfer designs and earlier credential stages are
    clearly marked historical. Translation completion/native-language review
    remains outstanding. Current redesign/settings/release guides win.
    **Owner ruling 2026-11-11 (item 26): translations stay English only.**

18. **Library conflict explanations — resolved 2026-11-09.** The Library now judges
    conflicts for the viewed profile, lists the competing files with revisions on the
    Providers tab, offers a read-only Compare and a Use This Copy action, and applies the
    owner's newest-revision rule: a strictly newest copy resolves the conflict
    (reported as "Resolved conflict"); ties and undated copies stay "Conflict". See
    the MIBs page rework section in [the redesign plan](redesign-plan.md). Not done: an
    Editor-based side-by-side merge (the owner has not decided whether it is wanted).
19. **Open a problem's MIB from the Problems view (requested 2026-11-11).** The
    Problems description shows the file name and line, but opening it means copying the
    name, switching to the Editor tab, opening the file and pasting. Add a direct way
    (for example double-click or a context-menu action) that opens that file in the
    Editor at the reported line. **Priority: medium** (owner, 2026-11-11). The
    search results already have "Open in Editor at this definition"; reuse that path.
    **Implemented 2026-11-12 (item 26):** an Open in Editor button and right-click menu
    in Problems, plus a right-click menu on the Library list.
20. **Line numbers in the Editor (requested 2026-11-11).** Show a line-number gutter
    in the MIB Editor, which also makes the line references in Problems usable. Check
    whether the existing `markerwidget` gutter can carry them. **Priority: high**
    (owner, 2026-11-11). **Implemented 2026-11-11:** the existing marker gutter now
    also shows line numbers (right-aligned, width grows with the line count, theme
    colours, numbers beside the first row of a wrapped line). Test `snmpb.markerwidget`.
    **Owner confirmed working 2026-11-11.**
21. **Results readability and layout (requested 2026-11-11). Priority: high**
    (owner, 2026-11-11; applies to all three parts). Three related changes; two are done
    and the third was dropped. **Status 2026-11-11:** Module column, colorized Value and CSV export in
    display order are implemented and **owner confirmed** ("I see module and I like
    the blue", "Copy as CSV works"). The Results/Log swap is **dropped**: the owner
    likes the current layout (2026-11-11).
    - *Module column:* split `MIB::object.instance` so the flat Results table shows
      Module | Object.Instance | ... with the rest following. Add the column; keep
      the existing columns, including the hidden metadata columns other features use.
      Make it hideable through the existing column-visibility setting. Objects the
      profile does not know leave Module blank. Table results have their own
      column layout and are handled separately. Owner decision (2026-11-11): the
      end column is the **received type** (what the device returned). Syntax is not
      needed in Results because the right-hand pane already shows it; hide the Syntax
      column by default (keep it available through column visibility). Check whether a
      bare wire-type difference (for example Counter32 returned for a declared
      Gauge32) already raises a Warning and add it if it does not.
    - *Colorized Value column:* make the Value stand out, using the same color the
      Log uses (owner, 2026-11-11: the "value" in the bottom Log box is a light
      blue; the two must match). The appearance code maps the original blue to the
      theme's Link color, so this is probably that color; confirm in the Log code. Must follow the Light/Dark/Follow System themes through the shared
      appearance colors (`appearancecolors.h`), keep contrast in both themes, and
      not collide with the existing warning highlight on a value mismatch. Check
      which Log color is meant before building.
    - *View menu choice to swap Results and Log:* a View-menu option, remembered
      between sessions, that exchanges the positions of Results (now under the
      Tree) and Log (bottom panel). Record the layout change in
      [the redesign plan](redesign-plan.md). A wider pane suits the extra Module
      column. **Dropped by the owner (2026-11-11).** The analysis stays for the record:
      Results is now a tab beside Watch
      and Macros in the Query workspace, and Log lives in the shared bottom panel with
      Output and Problems. A swap would move whole tabs between those areas and touch
      the workbench shell, focus routing and the activity badges, so it is larger
      than a menu toggle. Decide first whether the aim is to move Results to the
      bottom panel, or only to make the Results pane wider.
22. **Search field also shows the selected OID (requested 2026-11-11). Priority:
    high** (owner). Give the "search MIBs by name or OID" field above the Tree a
    second use: each time the user clicks an object in the Tree, the field shows that
    object's current OID. Design to settle before work: a query the user has typed
    must not be overwritten by a selection (for example show the OID only when the
    field is empty or not focused, or use a separate read-only line), the OID must be
    copyable, and typing or pasting an OID must still search and jump.
    **Implemented 2026-11-11** (`selectedoidfield.*`, test `snmpb.selectedoidfield`):
    the field shows the selected object's OID unless the user is typing in it,
    clicking in selects the shown OID so typing replaces it, and Enter still searches
    or jumps. Awaiting owner review.

23. **New application icon (2026-11-11).** Replaced the old SnmpB art with an
    original compass-in-a-ring icon chosen by the owner (`app/images/snmpb.svg`,
    `.png` 256 px, multi-size `.ico`, `.icns`). Windows uses the `.ico` through
    `snmpb.rc`; the main window uses the `.png`. Not done: `app/CMakeLists.txt` sets
    no `MACOSX_BUNDLE_ICON_FILE`, so the macOS bundle does not use `snmpb.icns`
    today; and the Linux desktop entry (`Icon=snmpb`) has no installed icon file
    named `snmpb`. A simplified 16 px variant was considered and not requested.
    **Update 2026-11-11:** `app/CMakeLists.txt` now copies `snmpb.icns` into the
    macOS bundle and sets `MACOSX_BUNDLE_ICON_FILE`; this is untested locally and
    needs the macOS CI build and a look on a Mac. The Linux package is a portable
    archive that installs no desktop entry, so there is nothing to wire there; the
    in-app window icon comes from `snmpb.png`.

24. **Bottom panel View menu and Help link (owner feedback 2026-11-11).** The View
    menu had a separate entry for each bottom tab (Output, Log, Problems) plus a panel
    toggle and the Operations button. It now has one toggle, "Show/Hide Operations
    panel" (Ctrl+J), the same as the Operations button; tabs are chosen by clicking
    them. Help gained "Getting Started Guide" (F1), which opens the online guide at
    `docs/getting-started.md` on the GitHub `main` branch; the guide is also packaged
    as `getting-started.md`. The per-tab commands remain as unlisted actions so
    automated checks can open a page. Awaiting owner review.

25. **Stability sweep, 2026-11-11 (item 10 of the release list).** Debug build under the
    address sanitizer: 74/74 pass with leak detection off (the documented parser residuals);
    strict leak checks with detection on pass for the new widgets and the changed Results,
    macro, table and report code (6/6). The Qt difference between CI (6.10.3) and the VM
    (6.11.2) is intentional and stays: CI cannot install 6.11.x with its current installer
    action, 6.10 is the project minimum, so CI covers the oldest supported Qt and the VM the
    newest; revisit when the installer supports 6.11.x. A headless startup against a copy of
    the owner's real Extreme collection (1,263 files, 69 MB) completed in 24 s with a 240 MB
    peak and no crash, but the smoke harness checks its own small fixtures, so this is not
    evidence about how the Library and profiles handle the collection. Not done: a purpose-built
    headless real-collection check (index counts, profile contents), and parser/scanner leak
    work (item 12), which stays reserved for deliberate, compatibility-tested changes.

26. **Post-RC1 batch, 2026-11-11.** Owner rulings: export is deferred (CSV first, JSON a
    possible later choice); Watch columns/tables, parser cancellation and the walk-backed
    simulator are deferred; translations stay English only; Issues are enabled; line-ending
    identity stays raw SHA-256. Implemented, awaiting owner review: Watch polls are recorded in
    the request Log (one entry per poll); incoming SNMPv3 notifications try every saved variant
    of a user name (`USM::add_notification_variant`, authentication-digest match, documented
    limitation in [USM credential management](usm-credential-management-v2.md)); **Copy as
    Command** (tree right-click: snmpget, snmpgetnext, snmpbulkget, snmpwalk) writes the
    SNMPv3 user, level and protocols with passphrase and community placeholders (Net-SNMP does not prompt, so it must be filled in) and never a real secret; Problems has an
    Open in Editor button and right-click menu, and the Library list has a right-click menu;
    files with a MIB extension but no module definition get a "Probably not a MIB" note. A
    `v*` tag now publishes a GitHub Release (pre-release for `-rc`) from the CI archives.

27. **Release and distribution pass, 2026-11-12.** Owner rulings: no Intel Mac build; bundled-Qt
    or AppImage Linux build deferred; trap history stays unstored; compact density deferred
    until after GA and user feedback; legacy tree/dialog code is not removed yet; provider-pin
    editor not scheduled. Implemented: `v1.0.0-rc.2` published (Copy as Command including
    **With keys (lab use)**, which writes RFC 3414 master keys `-3m`/`-3M`); the release label
    now lives in one file, `cmake/ReleaseLabel.cmake`, read by CMake, packaging, the archive
    verification scripts and the workflow, and a tag that does not match the label fails the
    release job; release notes are the stable `docs/release-notes.md`; **Log** is a top-level
    workspace (Query | MIBs | Traps | Log) and the bottom panel keeps Output and Problems (a
    saved "log" panel selection falls back to Output); Qt/LGPL: LGPL-3.0 and GPL-3.0 texts ship
    under `share/snmpb/licenses/Qt/`, `NOTICE.md` has a Qt section (dynamic linking, where to
    replace Qt, source location), the macOS archive now looks for the Qt SPDX inventories like
    Windows (verification requires them on both), and `third-party-dependencies.md` lists the
    bundled Qt modules and the three non-Qt Windows DLLs. Owner USPTO search found no exact
    "MIB Navigator" mark (not a clearance; still the owner's item).

28. **CI failure analysis, 2026-11-15.** All failed workflow runs from 2026-11-12 to 2026-11-13
    were examined (logs, not guesses):
    - `snmpb.release-tree-policy` on Windows and macOS (runs for `9d0c4f6`): the test fixture
      lacked the Qt inventories; fixed in `5115b2f`.
    - `snmpb.mib-environment-disk-cache` on Windows (runs for `80f4d92`): an open cache file
      could not be deleted on Windows; fixed in `9166449`.
    - `snmpb.tolerance-scenarios` on Linux (the `modernize/qt6-cmake` run for `9166449`; the
      `main` run of the same commit passed): a **smoke-harness defect**. The startup
      `profileRuntimeFailed` handler in `app/main.cpp` stayed connected after the smoke run began.
      The "late MIB" scenario adds and then removes a MIB file; a background Environment build
      that loses the file mid-read legitimately reports "Profile member file is no longer
      readable", and the leftover handler turned that into a launch failure (it truncated
      `launch-smoke.log` and exited with code 1). The handler is now disconnected when the first
      Environment is ready. The product behavior (the build fails closed and is superseded by
      the next build) is unchanged. The test is slow (about 14–15 minutes on the CI Linux runner)
      and passes in that time; its duration is not the failure.
    - One macOS job was cancelled (2026-11-12) and two runs from 2026-11-11 never left the
      queue; neither produced a test result, so they say nothing about the code.
    Not independently reproduced locally: the race is timing dependent, so the evidence is the
    CI log and the code path, not a failing local run.

29. **Owner-directed batch, 2026-11-19.** Owner go-ahead for: parser leaks, compiler warnings,
    bounded shutdown, an optional engine-ID field, and a real-collection check using the
    owner's Extreme MIBs (`.../Extreme Networks/5520.9.4.1.0_mib/mibs`, 98 files, read only;
    all work used a byte-identical copy, SHA-256 verified, with an isolated settings folder).
    - **Compiler warnings: 0.** A clean Release build reported five distinct warnings; all are
      fixed. SNMP++ `UdpAddress::format_output` and `TimeTicks::get_printable` now use bounded
      `snprintf` (address text limited to 64 characters; the TimeTicks value is masked to its
      32 wire bits, so LP64 and Windows format identically and the day count fits the buffer).
      libsmi's `smiyyerror` takes `const char *` (the generated parser is untouched). A test
      ignored the result of `QFile::open`; it now checks it. Output for valid values is
      unchanged. Not changed: SNMP++ still renders the largest unsigned IPv6 scope IDs as
      signed in printable text (item 12).
    - **Parser leaks: reduced 78%, not eliminated.** Measured with a scratch harness that loads
      the 98 Extreme MIBs, calls `smiExit`, and does it again (a parser reset): 293,694 bytes in
      7,032 allocations before, 64,408 bytes in 2,910 after, no crash or double free. Two safe
      changes: `smiGuessModuleLanguage` freed nothing it allocated, and the pending
      (forward-referenced) node trees that `loadModule` deliberately leaves alive for the
      session (Objects still point into them; see the comment in `smi-data.c`) are now
      recorded on the handle and freed by `smiExit` after everything that could refer to them.
      Nothing is freed earlier than before. Identical results: the full node/OID/type dump
      (19,816 lines) and all diagnostics are byte-identical before and after. What remains:
      about 90% is token strings the generated scanner/parser allocate and some grammar paths
      never free (`scanner-smi.l` identifiers), and about 6 KB of range lists in
      `parser-smi.y`. Fixing those means per-rule edits to the generated parser, which the
      project rules reserve for a deliberate, separately reviewed change; they were not made.
    - **Bounded shutdown.** The MIB engine can now be given a deadline
      (`MibEngine::armShutdownDeadline`). `Snmpb::Shutdown` arms 5 seconds; every wait for the
      parser (`drain`, `shutdown`) then stops waiting at the deadline. If a parse is still
      running, `main()` flushes settings and the log after every `aboutToQuit` handler has run
      and ends the process (`_Exit`), because normal teardown would free state the parse is
      using. Tests: `snmpb.mib-engine` covers the timed drain and a child process whose parse
      never finishes. The forced-exit step in `main()` is a few lines and is covered by that
      child-process mechanism, not by launching the whole application with a stuck parse.
    - **Optional Device engine ID** on SNMPv3 credentials: see
      [usm-credential-management-v2.md](usm-credential-management-v2.md).
    - **Real-collection check (closes the "not done" in item 25).** The application itself,
      offscreen with isolated settings, against the copy of the Extreme MIBs, with the
      Extreme automatic profile selected: environment **Complete, 110 modules loaded, 0
      failed, 0 errors, 2 warnings, 514 notes**; 249 smoke checks passed, 0 failed; 72 s and
      392 MB peak on a Debug build. The two warnings are vendor data the app tolerates:
      `def.my` (a helper file that is not a MIB) and a parse error at `rfc4293.mib` line 2548.
      A first run that left the default Standards profile selected reported Partial
      (7 loaded, 7 not in the Library), because the copy deliberately holds no Standards
      folder; that says nothing about the Extreme MIBs.
    - **Sanitizer limits (environment, not defects).** Debug suite 77/77, five libsmi goldens
      5/5, `git diff --check` clean. Under AddressSanitizer (leak detection off, as documented)
      the whole suite passed except four tests that timed out: `launch-smoke` and two
      `startup-close-*` timed out while a Release build shared the 4 cores and passed when
      rerun alone; `tolerance-scenarios` exceeds its 1800 s cap under the sanitizer even
      alone (21 scenarios passed first, with no sanitizer error). The live scenario alone
      has a hardcoded 120 s cap: with the cap raised it passes in 156 s on this change and in
      159 s on the previous commit (292 checks vs 297, the difference being the five new
      engine-ID checks), so the overrun is not new. Not done: the scenarios after the live one
      have not run to completion under the sanitizer (they pass in Debug); the sanitizer caps
      in `app/CMakeLists.txt` and `RunSnmpbToleranceScenarios.cmake` are tuned for a faster
      machine and would need raising to make that run routine. Strict leak detection still
      fails the five smilint goldens (they leak scanner strings, 631 bytes for IF-MIB now,
      1,173 before), as before.

30. **Autonomous release-readiness follow-up, 2026-11-28.** Re-establish local
    Debug/Release/ASAN validation after the VM move, audit platform warnings,
    reconcile current documentation and prepare a persistent manual install.
    The pointer formatter now uses a pointer-width integer, Windows native
    socket conversion availability is detected rather than conflicting with
    SDK imports, and exact-file dependency explanations cover the omitted enum.
    `SNMPB_TEST_TIMEOUT_SCALE` consistently scales outer workflow deadlines for
    slower sanitizer runs without changing assertions or network retry settings.
    Generated parser/scanner sources and all MIB bytes remain unchanged. See
    [the validation report](release-readiness-validation.md) for final evidence,
    retained warnings/leaks and the remaining manual/native acceptance gates.

## Optional or conditional decisions, not scheduled commitments

- **Compiled/persisted MIB data and Environment cache policy (step 15):** the on-disk
  Environment cache was added in `80f4d92` (2026-11-13; see the release notes). Further
  persistence/LRU work only if measured startup/search/memory behavior needs it.
- **Implementation check (step 19):** compare a live device with its selected
  profile; optional and separately authorized.
- **Additional UI decisions:** a general compact-density setting (deferred until after GA
  and user feedback); a provider-pin editor (the resolver already supports pins; not
  scheduled); and removal of unused legacy tree/dialog code after a call-path audit (not
  yet, owner 2026-11-12). Moving Log to a top-level workspace is done (item 27).
- **Trap history extensions:** history is in memory and record-bounded, not
  persisted or byte-budgeted. Additional retention controls need a product
  decision; current retained traps intentionally follow the active MIB Profile.
- **Catalog enhancements:** automatic update comparison needs reliable revision
  metadata; current IANA data does not support it. Additional RFC/other catalog
  extraction/mappings are separate from the working manual RFC extractor.
- **Candidate features from the 2026-11-11 competitive review** (none approved
  or started; all must stay within the lab/MIB-engineering scope, not NMS
  features such as alerting, dashboards, inventory or scheduled polling):
  - *Copy as command:* copy the equivalent `snmpget`/`snmpwalk`/`snmpset` line
    for an object or table using the current target, credential and OID. Two
    levels (owner design, 2026-11-11):
    1. Secret-free command (built). Writes the matching syntax (`-l`, `-u`, `-a`,
       `-x`) with the placeholders `-A '<authentication passphrase>'` and
       `-X '<privacy passphrase>'`. Net-SNMP 5.9 does NOT prompt for passphrases;
       without them it fails with "USM generic error" (verified 2026-11-12).
       v1/v2c use a `<community>` placeholder.
    1b. With keys, lab use (built, owner decision 2026-11-12). The tree submenu
       "With keys (lab use)" writes `-3m`/`-3M` master keys (RFC 3414 hash of the
       passphrase, no engine ID needed, works on any device) instead of the
       placeholders, and the status bar warns that the command is secret-equivalent.
       AES-192/256 keep the placeholder. Verified against a real switch (one Get).
    2. Optional later: a localized key generated for the current target
       (needs its engine ID, which is read from the device; tied to that engine
       and to the auth/priv protocols; never stored, to stay consistent with
       the no-saved-devices model).
    Companion ideas, not decided: a generated `snmp.conf` snippet with the
    non-secret `def*` settings; `mibdirs`/`mibs` for the active profile (default
    to numeric OIDs, since net-snmp's parser is stricter than the patched
    libsmi); import credentials from an existing `snmp.conf` into the vault.
    Never modify the user's `~/.snmp/snmp.conf`.
  - *Semantic MIB diff:* compare two versions of a module by object (added,
    removed, changed syntax/status/access/enums/index), building on the Library
    text Compare. **Priority: medium** (owner, 2026-11-11).
  - *Notification tester:* build a trap or inform from a `NOTIFICATION-TYPE`,
    fill varbinds from the MIB and send it to a chosen target (see the trap/inform
    sender idea below). **Priority: low; possible future feature** (owner,
    2026-11-11).
  - *Headless command line:* for example a collection check and a walk with
    JSON/CSV output and exit codes, so the tolerant parser can lint vendor MIB
    drops in CI. **Status: deferred, below low priority; kept on record, not
    planned** (owner, 2026-11-11).
  - *Export:* tree or module to CSV/JSON/HTML, and walk and table results to CSV
    (table CSV already exists). **Priority: medium** (owner, 2026-11-11). Results
    exports must not include credentials. Owner request (2026-11-11): the user
    chooses which columns to export (for example only Object and Value, without
    Module and Type); consider reusing the Results column-visibility setting.
    Owner request (2026-11-11): from a Query Macro run, export **every result group
    (objects and values plus each table) into one file**. Results show one group per
    tab; the owner finds that fine but wants one export of all of them. Options to
    decide: one CSV with a titled section per group (groups have different columns, so
    sections are separated by a blank line and a title row), a JSON file with one
    entry per group, or a spreadsheet (.xlsx would need a library). The per-group
    column choice above should apply to each group.
  - *Walk-backed simulator:* answer GET/GETNEXT/GETBULK from a saved walk; needs a
    decision because saved-walk import is currently out of scope. **Status:
    completely deferred** (owner, 2026-11-11). If ever built, it would likely be a
    separate application (for example alongside GNS3), not part of MIB Navigator;
    the owner is unlikely to implement it.
  - *SNMPv3 failure explainer:* map timeouts and `usmStats` counters to plain
    causes (engine ID, authentication, time window, unknown user); extends the
    existing refusal explanations. **Priority: high** (owner, 2026-11-11).
    **Partly implemented 2026-11-11:** REPORT-based explanations already existed; added
    a v3-specific timeout message (target, user, security level, likely causes, honest
    about what cannot be known) for Get/Get Next/Get Bulk/Set, for a Walk that never
    gets an answer, and for Detect; and the snmpUnknownContexts /
    snmpUnavailableContexts reports. **Update 2026-11-11:** table, table-row and
    instance-list requests that get no answer at all now give the same SNMPv3 explanation (a
    device that answered first keeps the plain timeout). Say
    what was observed and what could not be known; do not guess when an agent
    sends no report. Test with a scripted transport.
  - *Missing-import message (rescoped by the owner, 2026-11-11):* diagnose only; do
    not fetch, add or change anything. For an unresolved IMPORTS entry, say which
    module is missing and why, and suggest what to do. If the collection has a file
    declaring that module but the profile excludes it: "Missing module `<name>`:
    not included in this profile. Consider adding `<path>`." If no file in the
    collection declares it: "Missing module `<name>`: no file in the collection
    declares it." **Already implemented** in the Problems report
    (`mibproblemreport.h`, "Missing dependency": unresolved says the module "is not in
    your MIB Library"; out-of-scope lists the file paths and says to add the folder or
    file to the profile). No change made 2026-11-11. Uses the existing dependency index (declared module names), with
    no extra parsing. No network access and no automatic repair. **Priority: high**
    (owner, 2026-11-11). First compare with the wording the Library and Problems
    view already show, and change only what is missing.
  - *OID calculator:* **closed; already implemented** (owner, 2026-11-11). Typing a
    name such as `ifTable` in the search above the tree lists every match, and the
    context menu has Show in MIB tree, Open in Editor at this definition, and Copy
    OID. The follow-up is item 22.
- **Library flag for bootstrap/definition files (2026-11-11):** a vendor file such
  as Extreme's `def.my` (module `START-MIB`) redefines standard roots and
  textual conventions and produces a parse error ("registers object identifier
  already registered by `org`"). Owner suggestion (2026-11-11): keep this simple
  and show it only as an entry in the Problems tab at the bottom, for example a
  note that the file redefines standard roots and nothing imports it, not a new
  Library screen or an exclusion mechanism. Do not hard-code vendor names.
  **Priority: high** (owner, 2026-11-11).

## Historical ideas awaiting triage

[todo.txt](../todo.txt) preserves the old SnmpB backlog. Unverified old reports
are not confirmed current bugs. Remaining ideas needing a decision include OID/
source bookmarks, multiple Editor documents, table mirroring, a trap/inform sender,
packet/session capture, Editor SMI dialect/severity controls, a smaller privileged
trap-receiver helper, character-encoding cleanup and reviewing other forks.
Historical macOS editFinished/multiple-varbind crash reports and incomplete
UCD-SNMP-MIB loading require current reproduction before scheduling a fix.

Do not reopen completed CMake/out-of-tree/CI groundwork, table index decoding,
trap clearing, source navigation, busy/Stop behavior or credential Name/Version
columns. Graphs, Discovery, saved devices and offline saved-walk browsing are
retired/out of scope, not outstanding tasks.

## Earlier approved checkpoint

[Finishing validation](finish-review-validation.md): 65/65 deterministic tests,
all 27 tolerance scenarios, five libsmi goldens, focused 7/7, ASAN 8/8 and strict
widget leak checks 5/5 passed. Release install/dependency and installed workflows
passed. Source hashes match that run; this approval/inventory update changes
only documentation. Rebuilding after the commit will update About's build revision;
the existing installed artifact correctly retains its pre-commit build identity.

    **Acceptance evidence, 2026-11-12.** *Real device (owner-authorized, Gets only):* one SNMPv3
    authPriv Get of `sysName.0` through the application's own `SnmpPlusTransport` succeeded on
    172.16.50.32 and .34; .31 and .33 did not answer (timeout, as before). The harness read the
    credentials from the environment only and was deleted; nothing was stored. It needs the
    default `v3MP::I` the application creates at startup, which a bare harness must create too.
    *Real collection (owner's 1263-file, 69 MB Extreme Networks + Standards collection, tested on a
    byte-exact copy; the copy and the original were verified byte-identical after the runs):* the
    window is shown in 4.8 s on a cold start (index of 1262 files built in 3.4 s) and 1.8 s on a
    restart; the `auto:Extreme Networks/Fabric Engine` profile resolves 396 modules from 453
    roots with 0 unresolved dependencies and loads with 0 errors, 38 warnings and 1564 notes
    (libsmi tolerates `START-MIB` re-registering an OID). **Finding:** the profile's runtime
    environment needs about 65 s in the background (parse of 396 vendor modules, 4-core VM,
    Release build) on every start; the window and Standards stay responsive meanwhile but the
    Fabric Engine tree is not usable until it finishes. This is the measured evidence item
    "Compiled/persisted MIB data and Environment cache policy (step 15)" was waiting for;
    decision needed before 1.0.0 final. The runtime also writes its staged files to
    `~/.cache/SnmpB` regardless of the settings location.

    **Saved-Environment cache, 2026-11-12 (owner approved).** Implemented and verified on the
    owner's collection (byte-exact copy): cold 65 s, restart 0.9 s load with identical results (396
    modules, 0 errors, 38 warnings, 1564 notes, 42,315 nodes, 7.5 MB on disk); a damaged copy is
    rejected, removed, rebuilt and re-saved; one edited MIB file makes the old copy unreachable;
    reverting the edit finds the original copy again. See redesign plan step 15. **Still open:**
    (a) an Editor Verify triggers `RestoreProfileRuntime`, which still re-parses the whole profile
    (about 65 s for Fabric Engine) because it is deliberately uncached; whether it may use the
    saved copy depends on whether anything needs the live parser restored, to be decided with a
    GUI check; (b) after a restart the Fabric Engine tree is ready about 11 s after launch, of
    which about 9 s is profile planning and catalog preparation before the environment is even
    requested, the next performance target; (c) the first load of any new or changed profile
    still takes the full build time.

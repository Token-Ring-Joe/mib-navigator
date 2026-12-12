# MIB Navigator

A free, cross-platform graphical SNMP and MIB engineering tool for lab and MIB
work, built with Qt 6 Widgets and CMake. It is not a network management system.

MIB Navigator keeps what made [SnmpB](https://sourceforge.net/projects/snmpb/)
useful, namely its tolerance of real-world and imperfect vendor MIBs, and adds a
modern interface around it.

## Download and install

**MIB Navigator 1.0.0 is available** on the [Releases page](https://github.com/Token-Ring-Joe/mib-navigator/releases/tag/v1.0.0). No GitHub login is needed.

| Platform | Download | Installation |
|---|---|---|
| Windows x64 | [Installer (.exe)](https://github.com/Token-Ring-Joe/mib-navigator/releases/download/v1.0.0/MIB-Navigator-1.0.0-windows-x64.exe) | Run the installer and follow the prompts. |
| Ubuntu 24.04 LTS and newer, x86-64 | [Debian package (.deb)](https://github.com/Token-Ring-Joe/mib-navigator/releases/download/v1.0.0/MIB-Navigator-1.0.0-linux-x86_64.deb) | Open the package with your software installer, or run `sudo apt install ./MIB-Navigator-1.0.0-linux-x86_64.deb`. |
| macOS Apple Silicon | [Disk image (.dmg)](https://github.com/Token-Ring-Joe/mib-navigator/releases/download/v1.0.0/MIB-Navigator-1.0.0-macos-arm64.dmg) | Open the image and drag MIB Navigator to Applications. |

The Windows installer is unsigned and may trigger SmartScreen. The macOS app is
unsigned and not notarized, so Gatekeeper may require approval in Privacy &
Security. The macOS release is for Apple Silicon; an Intel Mac build is not
currently provided. The Ubuntu package includes a private Qt runtime and does
not replace your system Qt.

The application normally stores its MIB collection under
`Documents/MIB Navigator/MIBs`. Installing or removing the application does
not remove your MIB collection, profiles, credentials or settings. See
[getting started](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/getting-started.md).
In the application, press **F1** for offline help.

Report bugs or ask questions in [Issues](https://github.com/Token-Ring-Joe/mib-navigator/issues).

## What it does

- **Tolerant MIB parsing.** A patched libsmi loads vendor MIBs that stricter
  parsers reject, and reports problems as actionable diagnostics instead of
  failing.
- **MIB Library.** Point it at a folder of MIBs. It indexes every module,
  provider, file and dependency, and flags missing dependencies and conflicting
  copies of the same module.
- **MIB Profiles.** Product folders become **Automatic** profiles
  (for example `Extreme Networks/Fabric Engine/`). You can also build **Custom**
  profiles for a lab, a customer or a troubleshooting subset. The MIB tree shows
  only the selected profile.
- **SNMPv1, v2c and v3 operations.** Get, Get Next, Get Bulk, Set and Walk, with
  a responsive Stop, a global SNMPv3 context name and plain-language explanations
  of SNMPv3 refusals.
- **Results.** Browse sparse tables in Grid, inspect individual values in
  Bindings, or read the response in Text. Switch between raw and interpreted
  values, inspect a binding with its captured MIB definition, and copy filtered
  results as text or CSV. Table queries support decoded indexes and exact row
  selection.
- **Query Macros.** Saved, editable query definitions that run captured
  scalar, exact-instance and table requests (all rows, fixed rows, or rows you pick
  when it runs) and show grouped results.
- **Watch.** Poll values at per-row intervals. Each Watch keeps the target,
  port, credential and context it was created with, and starts paused after a
  restart.
- **Traps.** Typed notification history that is reinterpreted against the active
  profile, with Copy source IP.
- **Search and diagnostics.** Search the collection by name or OID and verify
  files in the Editor. The shared panel contains Inspector, Operations, and Log.
  Use Problems to review failed requests, MIB profile diagnostics, or background
  MIB tasks with issues.
- **Light, Dark and Follow System themes.**

## How a session works

Three independent controls sit at the top of the main window:

| Control | Meaning |
|---|---|
| **Target** | A typed IP address or hostname, with recent history |
| **Credential** | A saved, reusable SNMP credential managed on its own screen |
| **MIB Profile** | The MIB environment used to interpret results |

Port, timeout and retries are global settings in the menu. There is no
address book or device inventory.

## MIB collection layout

MIB source files live in a visible folder you choose in **Preferences**
(default `Documents/MIB Navigator/MIBs/`):

```text
MIBs/
    Standards/            IETF, IANA, IEEE ...
    Unassigned/
    <Vendor>/
        <Product>/        becomes an Automatic profile
```

`Standards` and `Unassigned` feed the global Library but do not create product
profiles. Vendor and product names are not hard-coded. Indexes, caches and
settings are stored separately in the application data folder, never in your MIB
folder.

## Building

The repository default branch contains older development source. To build the
published 1.0 release, check out the `v1.0.0` tag. Requirements are CMake 3.22
or newer, a C++17 compiler, Ninja (recommended) and Qt 6.10 or newer (Core,
Widgets, Network, Svg).

```bash
git clone --branch v1.0.0 https://github.com/Token-Ring-Joe/mib-navigator.git
cd mib-navigator
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix /path/to/install
```

The patched libsmi, SNMP++ and crypto code are bundled as independent CMake
targets. See [build and release validation](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/release-candidate-validation.md)
for the full workflow.

## Documentation

- [Getting started](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/getting-started.md) walks through adding MIBs and
  querying a device. In an installed 1.0.0 build, press F1 for the
  [offline help](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/help/index.html).
- [Redesign plan](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/redesign-plan.md): product direction and build order
  (authoritative)
- [Release notes and downloads](https://github.com/Token-Ring-Joe/mib-navigator/releases/tag/v1.0.0)
- [Outstanding tasks](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/outstanding-tasks.md)
- [Query Macros design](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/query-macros-v1-design.md) and
  [completed v1 milestones](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/query-macros-milestone-4.md)
- [Current release-readiness validation](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/release-readiness-validation.md)
- [MIB architecture](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/mib-architecture.md) and
  [SnmpB MIB compatibility audit](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/snmpb-mib-compatibility-audit.md)
- [Third-party dependencies](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/docs/third-party-dependencies.md)

Graphs, Discovery and saved-device management from SnmpB are retired.

## Origin and license

MIB Navigator is a substantially modified continuation of the GPL-licensed
[SnmpB](https://sourceforge.net/projects/snmpb/) project by Martin Jolicoeur,
with later maintenance by Max ulidtko. It is **not** an official SnmpB release,
and no endorsement by the original authors is implied.

Distributed under GPL-2.0-or-later; see [license.txt](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/license.txt) and
[NOTICE.md](https://github.com/Token-Ring-Joe/mib-navigator/blob/v1.0.0/NOTICE.md). Bundled third-party components keep their own licenses.

Project source: <https://github.com/Token-Ring-Joe/mib-navigator>

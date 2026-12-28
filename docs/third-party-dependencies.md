# Bundled dependency inventory

Updated 2026-12-28 for the next release after 1.0.0. It describes the packages built by
`.github/workflows/build.yml`. The file lists come from the 1.0.0 packages, with the
changes listed under "Changes since 1.0.0".

## Components in every package

| Component | Version | Licence | Where the licence is |
|---|---|---|---|
| MIB Navigator, derived from SnmpB | Help > About | GPL-2.0-or-later | `SnmpB/COPYING`, `NOTICE.md` |
| libsmi | 0.5.0, locally patched | libsmi licence | `libsmi/COPYING` |
| SNMP++ | 3.3.10 | SNMP++ licence | `SNMP++/LICENSE` |
| LibTomCrypt | 1.17 | LibTomCrypt licence | `LibTomCrypt/LICENSE` |
| Open Iconic icons | repository copy | MIT | `icons/open-iconic/LICENSE.txt` |
| Ionicons icons | repository copy | MIT | `icons/ionicons/LICENSE.txt` |
| Table icons by Deemak Dakshina | repository copy, unchanged | CC BY 3.0 | `icons/deemakdakshina/COPYING`, credit in `NOTICE.md` |

Licence paths are under `share/snmpb/licenses/`. On macOS they are also inside the
application, under `Contents/Resources/licenses`. libsmi, SNMP++ and LibTomCrypt are
linked statically and their source is in this repository. The Devicons and Feather licence
texts are installed too, although no icon from those sets is currently built in.

The action icons in `app/icons/actions` were created for MIB Navigator during its 2026
redesign and are covered by the project's own licence. No third-party source is recorded.

## Qt and platform files

| Package | Qt | Qt parts included | Other files included |
|---|---|---|---|
| Windows x64 installer and ZIP | 6.10.3 (MSVC 2022), dynamic | Core, Gui, Widgets, Network, Svg; plugins for platform, styles, TLS (Schannel), network information, SVG icons, image formats and touch input | Microsoft Visual C++ runtime; `D3Dcompiler_47.dll`; `icuuc.dll` |
| macOS arm64 disk image and TGZ | 6.10.3 (Apple clang), dynamic | Core, DBus, Gui, Network, Svg, Widgets frameworks; plugins for platform, style, TLS, network information, SVG icons and image formats | none |
| Linux x86_64 `.deb` | 6.10.3 (GCC), dynamic | Core, DBus, Gui, Network, OpenGL, Svg, Widgets, Wayland client, XCB and EGLFS support; plugins for X11, Wayland and headless use | ICU 73.2 |
| Linux x86_64 TGZ | system Qt 6.10 or newer | none | none |

- **Qt** is used under the LGPL-3.0 and is not modified. In Qt's own inventories, every Qt
  library and plugin in the 1.0.0 `.deb` offers the LGPL. The GPL-only parts of Qt
  Wayland, which belong to its compositor, are not included.
- **ICU** is under the Unicode/ICU licence, in `ICU/ICU-73.2-LICENSE.txt`. The Windows
  `icuuc.dll` is a small forwarding library (ICU 72.1) that Qt's deployment tool adds.
- **`D3Dcompiler_47.dll`** is Microsoft's redistributable shader compiler. It is not open
  source and is added by Qt's deployment tool.
- **The Visual C++ runtime** remains under Microsoft's terms. See
  [Microsoft's redistribution guidance](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files).

### Third-party components inside Qt

Qt contains smaller libraries under MIT, BSD, Zlib, Apache and similar terms. Packages that
bundle Qt include, under `licenses/Qt/`:

- `Qt-6.10.3-third-party-notices.txt`: copyright notices and licence texts
- `qtbase-*.spdx`, `qtsvg-*.spdx` and, on Linux, `qtwayland-*.spdx`: Qt's inventories
- `LGPL-3.0.txt` and `GPL-3.0.txt`

The notices file is generated from Qt's source archives by `tools/generate_qt_notices.py`.
It belongs to one Qt version. Release checks reject a package whose Qt version has no
matching notices file.

### Replacing Qt

Qt is dynamically linked, so it can be replaced with another compatible build. The files are
in `bin/` and `plugins/` on Windows, `Contents/Frameworks` and `Contents/PlugIns` inside
the application on macOS, and `/opt/mib-navigator/lib` and `/opt/mib-navigator/plugins` for
the Linux installer. The packages are unsigned and nothing in the application checks these
files. macOS may require the changed application to be signed again locally with
`codesign --force --deep --sign -`.

## Corresponding source

MIB Navigator's source, including libsmi, SNMP++ and LibTomCrypt, is the
[tagged source for each release](https://github.com/Token-Ring-Joe/mib-navigator/tags).

Qt 6.10.3 source is in the
[Qt 6.10.3 source folder](https://download.qt.io/official_releases/qt/6.10/6.10.3/submodules/):

| File | SHA-256 |
|---|---|
| `qtbase-everywhere-src-6.10.3.tar.xz` | `383dc907816338f0cba72088a524c07458dfc69ce684ca9132fcc4fe91c24b0b` |
| `qtsvg-everywhere-src-6.10.3.tar.xz` | `b3223fe005f6a4c7f21f34e4ee6ce0094737cff9503ba15bbb171ac18794f76d` |
| `qtwayland-everywhere-src-6.10.3.tar.xz` (Linux installer) | `2e93322a86b562113cfa3a5f0aa8b1e4e185d6284af49b529578d27d52ca85d3` |

ICU 73.2 source is in the
[ICU 73.2 release](https://github.com/unicode-org/icu/releases/tag/release-73-2).

If any of these is unavailable, ask in the project's Issues and the maintainers will provide
the source.

## Changes since 1.0.0

- The Deemak Dakshina credit and CC BY 3.0 text are now installed. They were missing from 1.0.0.
- Qt's third-party licence texts are now installed. 1.0.0 had the inventories only.
- The ICU licence is now installed on Windows as well as with the Linux installer.
- `opengl32sw.dll`, Mesa's software OpenGL fallback, is no longer included on Windows. The
  application draws with Qt Widgets and does not use OpenGL.

## When the bundled Qt version changes

1. Download the matching `qtbase` and `qtsvg` source archives and check their SHA-256.
2. Run `tools/generate_qt_notices.py`; its header shows the command.
3. Update the version, checksums and file lists here and in `NOTICE.md`.
4. Check whether the bundled ICU version changed.

This inventory records what the packages contain. It is not legal advice. Earlier package
history is in the [release-readiness validation](release-readiness-validation.md).

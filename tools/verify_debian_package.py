#!/usr/bin/env python3
"""Check a Debian package without installing it on the host."""

import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile


def command(*args):
    return subprocess.run(args, check=True, text=True, stdout=subprocess.PIPE).stdout


def digest(path):
    return hashlib.sha256(path.read_bytes()).digest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("package", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("--allow-missing-qt-inventory", action="store_true",
                        help="for local system-Qt experiments only")
    args = parser.parse_args()
    package = args.package.resolve(strict=True)
    source = args.source.resolve(strict=True)
    control = command("dpkg-deb", "-f", str(package))
    version = command("cmake", "-P", str(source / "cmake/PrintReleaseLabel.cmake")).strip()
    for expected in ("Package: mib-navigator", f"Version: {version}"):
        if expected not in control:
            raise SystemExit(f"Package control is missing {expected}")
    depends = next((line for line in control.splitlines() if line.startswith("Depends:")), "")
    if not depends or "libqt6" in depends.lower() or "qt6-qpa-plugins" in depends.lower():
        raise SystemExit("Bundled Qt must not depend on distribution Qt packages")
    with tempfile.TemporaryDirectory(prefix="mib-navigator-deb-") as temporary:
        root = Path(temporary)
        command("dpkg-deb", "-x", str(package), str(root / "payload"))
        command("dpkg-deb", "-e", str(package), str(root / "control"))
        unexpected = {p.name for p in (root / "control").iterdir()} - {"control", "md5sums"}
        if unexpected:
            raise SystemExit(f"Unexpected Debian control scripts: {sorted(unexpected)}")
        usr = root / "payload" / "usr"
        application = root / "payload" / "opt/mib-navigator"
        required = [application / "bin/mib-navigator", application / "bin/qt.conf",
                    usr / "share/applications/snmpb.desktop",
                    usr / "share/icons/hicolor/scalable/apps/snmpb.svg",
                    application / "share/snmpb/help/index.html",
                    application / "share/doc/mib-navigator/installing.md",
                    application / "share/snmpb/licenses/Qt/LGPL-3.0.txt",
                    application / "share/snmpb/licenses/ICU/ICU-73.2-LICENSE.txt",
                    application / "share/snmpb/licenses/icons/deemakdakshina/COPYING"]
        for path in required:
            if not path.is_file():
                raise SystemExit(f"Package is missing {path.relative_to(root)}")
        if not args.allow_missing_qt_inventory:
            qt_notices = application / "share/snmpb/licenses/Qt"
            for module in ("qtbase", "qtsvg"):
                if not list(qt_notices.glob(f"{module}-*.spdx")):
                    raise SystemExit(f"Bundled Qt has no {module} license inventory")
        # The notices belong to one exact Qt version: the one actually bundled.
        qt_core = [p for p in (application / "lib").glob("libQt6Core.so.*.*") if not p.is_symlink()]
        if len(qt_core) != 1:
            raise SystemExit("Expected exactly one bundled Qt Core library")
        qt_version = qt_core[0].name.removeprefix("libQt6Core.so.")
        if not (application / f"share/snmpb/licenses/Qt/Qt-{qt_version}-third-party-notices.txt").is_file():
            raise SystemExit(f"Package has no third-party notices for Qt {qt_version}")
        top_level = {p.name for p in (root / "payload").iterdir()}
        if top_level != {"usr", "opt"} or list(usr.glob("*.md")) or list(usr.glob("*.txt")):
            raise SystemExit("Unexpected file at the package or /usr root")
        desktop = (usr / "share/applications/snmpb.desktop").read_text(encoding="utf-8")
        if "Exec=/opt/mib-navigator/bin/mib-navigator" not in desktop:
            raise SystemExit("Desktop launcher does not point at the private application")
        plugins = []
        for plugin in ("libqxcb.so", "libqwayland.so", "libqoffscreen.so"):
            matches = list(application.rglob(plugin))
            if len(matches) != 1:
                raise SystemExit(f"Bundled Qt platform plugin is missing: {plugin}")
            plugins.extend(matches)
        icu = [p for p in (application / "lib").glob("libicuuc.so.*") if not p.is_symlink()]
        if len(icu) != 1 or icu[0].name != "libicuuc.so.73.2":
            raise SystemExit("Bundled ICU version changed; update its license notice and verification")
        count = 0
        for kind, directories in (("mibs", ("iana", "ietf", "tubs")),
                                  ("pibs", ("ietf", "tubs"))):
            for directory in directories:
                for path in (source / "libsmi" / kind / directory).iterdir():
                    if not path.is_file() or path.name.startswith("Makefile") or path.name.endswith("-orig"):
                        continue
                    target = application / "share/snmpb" / kind / path.name
                    if not target.is_file() or digest(path) != digest(target):
                        raise SystemExit(f"Bundled {kind} file differs: {path.name}")
                    count += 1
        environment = os.environ.copy()
        for variable in ("LD_LIBRARY_PATH", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH"):
            environment.pop(variable, None)
        for binary in [application / "bin/mib-navigator", *plugins]:
            dependencies = subprocess.run(["ldd", str(binary)], check=True, text=True,
                                          stdout=subprocess.PIPE, env=environment).stdout
            if "not found" in dependencies:
                raise SystemExit(f"A dependency of {binary.name} could not be resolved")
            for line in dependencies.splitlines():
                if "libQt6" in line:
                    resolved = line.partition("=>")[2].strip().split(" ", 1)[0]
                    if not resolved or not Path(resolved).resolve().is_relative_to((application / "lib").resolve()):
                        raise SystemExit(f"{binary.name} resolved Qt outside its private bundle: {line}")
        print(f"Debian payload verified: {count} unchanged MIB/PIB files; shared libraries resolved")


if __name__ == "__main__":
    main()

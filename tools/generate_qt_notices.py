#!/usr/bin/env python3
"""Collect the third-party notices of the bundled Qt modules into one file.

Qt's SPDX inventories name each third-party component and its copyright, but do not
carry every licence text. This reads the notices from the matching Qt source archives.

    python3 tools/generate_qt_notices.py --version 6.10.3 \
        --source qtbase-everywhere-src-6.10.3 --source qtsvg-everywhere-src-6.10.3 \
        --spdx <Qt kit>/sbom/qtwayland-6.10.3.spdx.json \
        --output licenses/Qt-6.10.3-third-party-notices.txt

Run it again whenever the bundled Qt version changes.
"""

import argparse
import json
from pathlib import Path
import re

# Never part of a desktop package: test tools, other platforms, build tooling, Qt SQL.
EXCLUDED = ("/testlib/", "/testinternal/", "/3rdparty/android", "/3rdparty/gradle",
            "/3rdparty/wasm", "/3rdparty/sqlite")
RULE = "=" * 78


def read(path):
    data = path.read_bytes()
    try:
        text = data.decode("utf-8-sig")
    except UnicodeDecodeError:
        text = data.decode("latin-1")
    return "\n".join(line.rstrip() for line in text.replace("\f", "\n").splitlines()).strip("\n")


def as_list(value):
    return value if isinstance(value, list) else [value] if value else []


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", required=True)
    parser.add_argument("--source", type=Path, action="append", required=True)
    parser.add_argument("--spdx", type=Path, action="append", default=[])
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    for source in args.source:
        if f'"{args.version}"' not in (source / ".cmake.conf").read_text(encoding="utf-8"):
            raise SystemExit(f"{source} is not Qt {args.version}")

    def licence(identifier):
        # The SPDX MIT file is a template; Qt's Wayland copy is the plain permission text.
        if identifier == "MIT":
            path = args.source[0] / "src/3rdparty/wayland/protocols/MIT_LICENSE.txt"
            if path.is_file():
                return read(path)
        for source in args.source:
            path = source / "LICENSES" / f"{identifier}.txt"
            if path.is_file():
                return read(path)
        raise SystemExit(f"No licence text for {identifier}")

    def identifiers(expression):
        return [part.strip("() ") for part in re.split(r" (?:AND|OR|WITH) ", expression)]

    texts, components, seen = [], [], set()

    def add(module, name, version, expression, copyright_text, bodies):
        numbers = []
        for body in bodies:
            if body not in texts:
                texts.append(body)
            number = texts.index(body) + 1
            if number not in numbers:
                numbers.append(number)
        if not numbers:
            raise SystemExit(f"No licence text for component {name}")
        components.append((module, name, version, expression, copyright_text, numbers))

    for source in args.source:
        module = source.name.split("-", 1)[0]
        for path in sorted((source / "src").rglob("qt_attribution.json")):
            if any(part in path.as_posix() for part in EXCLUDED):
                continue
            # Qt's own scanner accepts raw line breaks inside strings, so strict is off.
            for item in as_list(json.loads(path.read_text(encoding="utf-8"), strict=False)):
                expression = item["LicenseId"]
                files = as_list(item.get("LicenseFiles")) or as_list(item.get("LicenseFile"))
                bodies = [read(path.parent / name) for name in files]
                # FreeType's file only describes the choice; the FTL is a separate text.
                wanted = [i for i in identifiers(expression) if not files or i == "FTL"]
                bodies += [licence(i) for i in wanted]
                lines = as_list(item.get("Copyright"))
                if item.get("CopyrightFile"):
                    lines = [read(path.parent / item["CopyrightFile"])]
                seen.add(re.sub(r"\W", "_", item["Id"]))
                add(module, item["Name"], item.get("Version", ""), expression,
                    "\n".join(lines), bodies)

    for inventory in args.spdx:
        data = json.loads(inventory.read_text(encoding="utf-8"))
        for package in sorted(data["packages"], key=lambda p: p["name"]):
            _, marker, identifier = package["name"].partition("_Attribution_")
            identifier = re.sub(r"\W", "_", identifier)
            if not marker or identifier in seen:
                continue
            seen.add(identifier)
            expression = package["licenseConcluded"]
            add(inventory.name.split("-", 1)[0], package["name"].partition("_Attribution_")[2],
                package.get("versionInfo", ""), expression, package["copyrightText"],
                [licence(i) for i in identifiers(expression)])

    out = [f"Third-party notices for Qt {args.version}", "",
           "MIB Navigator packages that bundle Qt include Qt libraries containing the",
           "third-party components below. The list covers the desktop builds on Windows,",
           "macOS and Linux; a package for one platform may not contain every component.",
           "Qt itself is used under the LGPL-3.0; see NOTICE.md.", "",
           "Generated by tools/generate_qt_notices.py from the Qt source archives.", "",
           RULE, "COMPONENTS", RULE]
    for module, name, version, expression, copyright_text, numbers in components:
        title = name if not version or version in name else f"{name} {version}"
        out += ["", f"{title} ({module})", f"Licence: {expression}",
                "Text: " + ", ".join(f"[{n}]" for n in numbers)]
        out += [line.rstrip() for line in copyright_text.splitlines() if line.strip()]
    out += ["", RULE, "LICENCE TEXTS", RULE]
    for number, body in enumerate(texts, 1):
        out += ["", RULE, f"[{number}]", RULE, "", body]
    args.output.write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
    print(f"{args.output}: {len(components)} components, {len(texts)} licence texts")


if __name__ == "__main__":
    main()

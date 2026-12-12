# Installing MIB Navigator

Installers and portable archives are separate downloads. All use the same MIB
collection, profiles, credentials and settings as the existing application.
Installing or removing the application does not remove those user files.

## Windows

Run the Windows setup executable and follow the prompts. MIB Navigator appears
in the Start menu and can be removed through Windows Installed apps. The unsigned
installer may produce a SmartScreen warning. The ZIP archive remains available
if you prefer to run the application from a folder.

## macOS

Open the disk image and drag MIB Navigator to Applications. The app includes its
own offline help, MIB seeds and license notices. Unsigned, unnotarized downloads
may require an explicit approval in macOS Privacy & Security before first use.
Remove the app from Applications to uninstall it.

## Ubuntu

The Debian package targets Ubuntu 24.04 LTS and newer. It includes its own Qt
runtime under `/opt/mib-navigator`; it does not replace your system Qt. Install
the release package, built on Ubuntu 24.04, with the software installer or run:

```sh
sudo apt install ./MIB-Navigator-1.0.0-linux-x86_64.deb
```

The application appears in the application menu. To remove it, use the software
installer or run `sudo apt remove mib-navigator`. Other distributions may use
the portable archive if their installed libraries meet its requirements.

The actual MIB collection is normally under `Documents/MIB Navigator/MIBs`.
Back it up along with your settings and credentials according to your usual
backup practice. Neither the package nor its uninstaller owns the collection.

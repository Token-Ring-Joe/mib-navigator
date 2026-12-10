# Getting started with MIB Navigator

MIB Navigator is a tool for browsing MIBs and querying SNMP devices in a lab or
while engineering MIBs. It is not a network management system: there is no device
inventory, discovery, alerting or scheduled polling.

This guide covers a first session. A complete offline help set is included in every
package and opens with **Help > Getting Started Guide** or F1.

## 1. Start it

Unpack the archive for your platform and run:

| Platform | Run |
|---|---|
| Windows | `bin/mib-navigator.exe` |
| Linux | `bin/mib-navigator` (needs Qt 6.10 or newer and the usual system libraries) |
| macOS | `MIB Navigator.app` |

The builds are unsigned, so Windows SmartScreen and macOS Gatekeeper warn on the
first launch. On Windows choose **More info**, then **Run anyway**. On macOS
right-click the app and choose **Open**.

The published Windows RC2 archive may also need Microsoft's x64
[Visual C++ Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist)
if it reports a missing `MSVCP140` or `VCRUNTIME140` DLL. New development packages
include those runtime files.

## 2. Add your MIBs

MIB Navigator reads MIB files from one visible folder, by default
`Documents/MIB Navigator/MIBs/`. To find it, open the **MIBs** tab, then
**Library**, and click **Open MIB Folder**. The folder can be changed in
**Settings > Preferences**.

Arrange it like this:

```text
MIBs/
    Standards/            IETF, IANA, IEEE ...   (shared standards)
    Unassigned/                                  (kept, but belongs to no product)
    <Vendor>/
        <Product>/        every folder here becomes an Automatic profile
```

For example, copy an Extreme Networks download into `MIBs/Extreme Networks/Fabric Engine/`
and an **Extreme Networks / Fabric Engine** profile appears. You do not create it.
Vendor and product names are not built in: any `Vendor/Product` folder works.

Library discovery and refresh never edit your MIB files. The Editor saves source
only when you request it. The index and caches live in the application data
folder, not in your MIB folder.

Some vendors ship helper files with MIB extensions (`.my`, `.mib`) that are not MIBs
for loading. If **Problems** reports an odd parse error from a file such as that,
move the file out of the product folder.

## 3. Pick a MIB profile

A **profile** is the set of MIBs used to interpret results. The Tree shows only
the selected profile.

- **Automatic** profiles come from your product folders. You cannot edit them
  member by member.
- **Custom** profiles are yours to edit: for example "lab", "customer X", or a
  troubleshooting subset.
- **Standards / MIB-II** is the default. There is no "all MIBs" profile, because
  loading everything is rarely what you want. Build a Custom profile if you do.

The first time you select a large profile (hundreds of vendor MIBs) it can take a minute to
load; the Tree fills in when it finishes and you can keep working meanwhile. MIB Navigator
saves the result, so the next start is fast, until you change a MIB file in that profile.

Choose one in the **MIB Profile** box at the top of the window. After you enter a
target and credential, **Detect** reads the device's `sysObjectID` and suggests the
profile whose MIBs describe that product. It contacts the device only when you
click it.

## 4. Set up a credential

Open **Settings > Credentials** and click **New**. Choose SNMPv1, SNMPv2c or
SNMPv3, then fill in the community string or the SNMPv3 user and passphrases.
Saved credentials appear in the **Credential** box at the top of the window and are
reused for any target.

To keep secrets encrypted on disk, use **Password protection** in the same window.
It is off by default.
For SNMPv3 notifications from one particular device, the optional **Device engine
ID** field distinguishes its credential when several credentials share a user
name. Leave it empty for a credential reused across devices.

## 5. Query a device

At the top of the window:

1. **Target**: type an IP address or host name. Recent targets are remembered.
2. **Credential**: pick the one to use.
3. **MIB Profile**: pick the MIBs that should interpret the answer.

Only query devices you are authorised to query. Port, timeout and retries are in
**Settings > Preferences**.

On the **Query** tab, select an object in the Tree and right-click for Get,
Get Next, Get Bulk, Walk, Table and Set. Results appear in the
**Results** tab beside the Tree.

- The search box above the Tree shows the selected object's OID. Click in it and type
  a name or a numeric OID to search every MIB in your collection.
- **Results** shows the module, object and instance, the value and the received
  type. Tables open in **Grid**. Choose **Bindings** to see individual received
  values or **Text** to read the response. Switch between **Interpreted** and
  **Raw** and filter or copy the results. Changing the view uses the same captured
  response. Warnings mark values that do not match what the MIB allows.
- Select a result and open **View → Inspector** to see its full OID and captured
  MIB definition. For a SET, Results shows the returned value on success. A
  rejected or unanswered SET shows the requested value as **unconfirmed**.
  After a timeout, check the value before retrying because the device may have
  applied the change.
- Right-click a value for **Watch** to poll it at an interval, with the change and
  rate since the last poll.
- **Macros** saves a query (scalars, specific instances or whole tables) so you can
  run it again.
- An SNMPv3 error report can identify an authentication, privacy, user, or
  context problem. A timeout shows that the device did not answer.

## 6. Check your MIBs

Open the **MIBs** tab.

- **Library** lists every module in your collection with its files, dependencies and
  conflicts, and flags missing imports and different copies of the same module.
- **Profiles** shows what each profile contains.
- **Editor** opens a MIB with syntax colouring and line numbers, and **Verify** checks
  it with the same tolerant parser the Tree uses.
- **Problems** (in the bottom panel while on the MIBs tab) lists what the parser or the
  Library found, with what it affects and what to try.

## 7. Traps

The **Traps** tab receives SNMP traps and informs and decodes them with the
selected MIB profile. For a mix of vendors, make a Custom profile that holds
the MIBs of all of them. Receiving traps may need elevated rights or a port
above 1024, depending on your system.

## 8. Inspector, Operations, Log, and Problems

Use **Panel** or **Ctrl+J** to show or hide the bottom panel. **View → Inspector**
opens the details for the selected tree object or result. **View → Operations**
shows active work and recent outcomes. Use **Stop** for a running foreground
query. Choose **Background MIB work** in History to see completed Library,
Editor, and profile tasks. **Retry** is available for an eligible failed
dependency check or IANA catalog refresh.

**View → Log** opens the session request history, including Watch polls. It
records the target, credential identity, outcome, and elapsed time. Passwords and
community strings are excluded.

**View → Query Problems** shows failures from foreground queries. Filter by
target, OID, outcome, or detail, then use **Copy report** to copy the matching rows.
Select a failure and choose **Show in Log** to see its request in the full history.
The connection bar's **Problems** menu also links to the MIB profile report and
recent background MIB problems when they are available.

## Release status and known limits

The exact version and source revision are shown in **Help > About**.

- Windows and macOS are built and tested by automation; real-machine testing is
  limited so far, and the first Windows tests were basic functionality.
- The builds are unsigned.
- Several features are intentionally missing: device inventory, discovery, graphs
  and saved-walk browsing were retired from SnmpB.
- English is the supported release language.

Project page: <https://github.com/Token-Ring-Joe/mib-navigator>. To report a
problem, open an issue on the project page and include your platform, the version from **Help > About**, and the exact
message. Do not share credentials or confidential MIBs.

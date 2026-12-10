# Manual real-device acceptance checklist

Current checklist: 2026-12-09. Perform only the applicable checks on devices
explicitly authorized for this acceptance session. This checklist grants no
network authorization. Record build identity from About, OS, device/firmware,
Target, credential display name and MIB Profile; never record credential secrets.
Use a deliberately safe writable object for any specifically authorized SET test.

## Connection and SNMP

- [ ] Type a Target and choose a reusable Credential and MIB Profile independently.
- [ ] SNMPv1/v2c GET, GETNEXT, GETBULK where applicable, and Walk return expected
      values/types; Walk ends at its boundary and Stop remains responsive.
- [ ] Sparse table grids include rows with missing cells; decoded string/IP,
      IMPLIED and AUGMENTS indexes match the device's data where available.
- [ ] Query Table > Select Instance retrieves exactly that row; Cancel preserves
      previous results and does not start retrieval.
- [ ] Applicable SNMPv3 security levels work; rejected credentials receive a clear
      explanation. Verify the global SNMPv3 context preference, including a
      nonempty context only where the authorized device supports it.
- [ ] A separately authorized safe single-object SET succeeds and reread confirms it.
- [ ] Switch a table between Grid, Bindings, and Text. Select a value and
      confirm Inspector shows the matching OID and value. Text and CSV copies
      include the expected filtered results.
- [ ] Results and Log agree on the request outcome. For a failed request,
      choose Show in Log in Query Problems and confirm it selects that request.
- [ ] Run a saved Query Macro with scalars/exact instances and table groups;
      grouped results and Stop work. Changing the connection bar does not
      retarget an existing run.

## Watch and profile detection

- [ ] Start Watch from the Tree or Results; inspect value/change/rate and raw data.
- [ ] Change the connection bar; the original Watch row keeps its captured Target
      and Credential reference. Pause, Resume and Remove work.
- [ ] Counter wrap/restart does not create a false rate spike, if a controlled
      fixture is available. Restart restores saved Watch definitions paused,
      with their captured target/port/credential/context and interval; explicit
      Resume starts fresh samples without restoring old rates.
- [ ] Click Detect only against the authorized Target; the proposed Profile is
      appropriate. A timeout/no match leaves the selection unchanged.

## MIBs and notifications

- [ ] Refresh product MIB folders; Automatic Profiles follow the collection.
      Inspecting a different profile in Profiles does not activate it in Query.
- [ ] Open and Verify a vendor MIB; diagnostics identify the source/line and the
      application remains responsive. Open MIB Problems for an active profile
      report and Operations for the outcome of a background MIB task.
- [ ] Receive authorized v1/v2c/v3 notifications where a sender is available.
      Raw/interpreted values, warnings and Copy source IP are correct.
- [ ] With same-username SNMPv3 credentials, an explicit Device engine ID
      selects the intended sender's credential from its first notification.
- [ ] Changing the active MIB Profile reinterprets retained trap history without
      changing the selected record. Clear History and the history bound work.

## Desktop and lifecycle

- [ ] Preferences, Credentials and Editor Find/Replace/Go to Line remain usable
      when resized. Keyboard Navigation reaches usable content controls.
- [ ] Restart restores window position, Query pane sizes, and the bottom
      panel's visibility, height, and selected tab. A changed monitor layout
      leaves the window accessible.
- [ ] F1 opens the packaged offline help.
- [ ] Close during an operation/verification and restart normally. Parser shutdown
      waits at most five seconds for parsing, then exits if needed. The trap
      listener can bind again.
- [ ] On an isolated test configuration, enable password protection, restart,
      try cancel-and-unlock and a wrong password, then confirm the saved
      credentials remain usable. Never record the master password or secrets.
- [ ] User configuration/credentials stay outside the install tree.

Graphs, Discovery and saved-device management are retired and are not acceptance
workflows. Query Macros v1 is implemented; Watch-all/table expansion is deferred.

**Telegram 101 for FM-1 · Build 871**

[Install in your browser](https://thebigbeat.app/fm1/telegram-101/install/) · [Player guide](https://thebigbeat.app/fm1/telegram-101/) · [Support](https://github.com/TexasRADIO/telegram-101-fm1-firmware/issues)

**Newer FM-1s**
- Works with the newer flash chip (UC25HQ80). On those units Build 857 could not save sounds or take a normal update.
- Sets up the newer screens fully at start. Build 857 could look washed out or stay blank on them.
- We have not been able to run this build on one of the newer units. If you have one, please [tell us how it goes](https://github.com/TexasRADIO/telegram-101-fm1-firmware/issues).

**Changing firmware**
- A normal update can replace Telegram 101 with Big Beat, BB-BOB or another FM-1 firmware. Build 857 refused Big Beat's package.

**Saving**
- A power cut in the middle of a save no longer locks your library. Build 857 could offer to clear all of it.
- Undo the last save: press SAVE, then REC, then hold GLO and turn SELECT anticlockwise. Do the same again to bring the save back.

**MIDI**
- Notes and Program Changes are no longer lost from USB MIDI when a lot is sent at once.

**Screen**
- Message cards on the home page stay up long enough to read, and the GLO help appears when you hold the button.

**Updating from Build 857**
- FM-1 with the original chip: use the installer as usual.
- FM-1 with the newer chip: Build 857 refuses the normal update. While it is running, hold OCT- and OCT+ together for five seconds to reach the updater, then choose Resume install on the installer page. We have not been able to try this on a newer unit.

Back up anything you need before installing.

**What was checked.** On one FM-1 with the original chip, this build installed, started, played with no audio fault, and was replaced by Big Beat with a normal update. An earlier test build, with the same saving, MIDI, update and sound code, also passed saving, undo, restart, USB MIDI output, and BB-BOB and back. Saving after a full power-off has not been checked on an FM-1.

Package SHA-256: `aa106afa808b6255ab90a4905dbc8311a9a959788b9756f052f5af4f38a5ba8d`. Firmware source: `ee852b7c2c1537c4fd52c296c0418ff9f1b19c2f`; the release tag adds only documents and the installer.

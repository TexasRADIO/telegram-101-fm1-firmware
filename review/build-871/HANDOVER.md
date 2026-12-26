# FM-1 release handover — 26 December 2026

Branch: snowsfields/fm1-release-871. Runtime commit: ee852b7c2c1537c4fd52c296c0418ff9f1b19c2f. Build871 package SHA aa106afa808b6255ab90a4905dbc8311a9a959788b9756f052f5af4f38a5ba8d. Local kit build/release-871-review.zip, SHA f3419d72e6b957e93bfa587eed538a69c717d7c5151d6da086bdb0cdc506485e.

Checks: pinned PI32 build, factory-only package verifier, static stack bounds, installer syntax and transport-mocked behavior pass. See QUALIFICATION.json for exact coverage and inherited867 evidence. Source comparison confirms only screen drawing/labels and redraw scheduling changed.

Device: released for other tasks at00:33:26UTC, supervisor21553 terminated. Last verified handback unmodifiedBigBeat160, stopped/REC off, original library and exact unsaved RAM working set restored. No device queries/writes or lease acquisition during871 preparation. Current identity may change under another task.

Next: keep checking issue2/PR1. A later bounded device slot must back up then-current state, verify independent recovery and matching return, install871 and check start/play/fault status, restore owner state and release promptly. Do not repeat unchanged save/undo/MIDI/R51 tests without a new reason. Then present final release decision to Joe. No merge/publication authorized; public857 remains unchanged.

PR3: supplied screen fix e577e27 applied as8b8edd0, make check and make screens pass, pushed. Elite hardware remains disconnected/unavailable for this work. Private full-flash/project/library snapshots stay outside Git and review delivery.

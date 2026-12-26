# FM-1 release handover — 26 December 2026

Branch `snowsfields/fm1-release-871`. Runtime source `ee852b7c2c1537c4fd52c296c0418ff9f1b19c2f`; product `FM-1_101871`. Package SHA256 `aa106afa808b6255ab90a4905dbc8311a9a959788b9756f052f5af4f38a5ba8d`.

Original 871 passed normal installation from published 161, independent boot identity, 298 incoming-note signal blocks and Play/Stop with audio fault 0. Return to unmodified published 161 passed. Its fresh current-owner 8,157-byte set (`bf8ea27a…99c25`) matched exactly afterward; stopped/REC off. The shared lease was released at 00:50:22 UTC; supervisor 27382 exited 0. No further device tests are planned for this candidate. Another task may subsequently change the unit.

Prior 867/private 870 evidence is separately labelled: distinct saves, undo/warm restart, USB MIDI output, standard 160 and full R51 round trips, and exact complete flash restoration. Physical LCD/key/listening/cold-power and newer-chip hardware coverage is not claimed.

Pinned build, independent verifier, static bounds and mocked installer checks pass. App free 5,180 B; static foreground/IRQ stack margins 15,852/5,228 B. All 87 compiled source inputs match Source.zip; held metadata, installer and firmware match. PR3 contains exact supplied screen fix 8b8edd0 and handover 0176ba2; host checks/screens pass.

Final local review kit: `build/release-871-review.zip`, 8,413,781 bytes, SHA256 `d84d989d37ecd43bfd8436dd6ff4b43a21a3251e71333e587ed6c51d52cbb090`. Includes candidate, source, ELF/map, evidence, installer, compatible returns and held publication files. Private raw snapshots and diagnostic binaries are excluded. No firmware binary has been uploaded to GitHub by this work.

Next: Joe's explicit merge/publication decision. If approved, recheck source drift; follow the held publication checklist and verify release/source/installer/hub hashes live. No merge, release asset upload or website deployment has occurred. Published GitHub metadata was independently rechecked as build-857.

Shared FM-1 notices continue at big-beat#455 after #6 reached 2,500 comments. #454 is the separate VIBE queue. The old #6 body is preserved verbatim beneath a continuation notice. Keep monitoring Telegram issue2/PR1 and #455.

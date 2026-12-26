# Held release preparation

Nothing here authorizes a merge, release upload or deployment. Joe must approve the exact 871 package and stated coverage limits.

After approval, recheck PR1 and compare all compiled inputs against build.json; if code changed, rebuild and qualify the new candidate. Merge the approved fix without overwriting collaborator work. Apply the held RELEASE.json/README/BUILDING metadata, retaining prior releases, and add the exact Firmware/Telegram-101-FM1-871.fwsc from assets. Keep FM1 and SMK37 releases separate.

Create build-871 against the reviewed source/metadata commit. Publish only the ASSETS.json files with their verified hashes and release notes. Source.zip contains the exact runtime code and BUILD-871 instructions. No private snapshots, diagnostic firmware, test libraries or ROM dumps belong in release assets.

Stage the website/hub update from the approved installer. Verify the live installer embeds product FM-1_101871 and SHA aa106afa808b6255ab90a4905dbc8311a9a959788b9756f052f5af4f38a5ba8d, and that release download, directory/hub and installer agree. Use the existing guide/support URLs; no unrelated instrument update. Verify the public source download and licences. Retain the earlier 857 release and compatible return packages.

Record published tag/commit, asset hashes, verified live URLs and any remaining physical coverage limits. Until those steps actually complete, the goal remains active and no release is claimed.

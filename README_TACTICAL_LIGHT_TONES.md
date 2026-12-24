<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 Tactical Light project contributors -->

# Tactical Light: start tone presets

Based on the user-supplied RadioFoundry Tactical Light source archive, Git archive
commit `888b3af3ede72f3d9e6f061492afd14addf802ca`. This is a modified source
candidate, not an official RadioFoundry release and not a flashable binary.
All original license notices are retained.

This follow-up targets commit `e487c76a`, the working FM/DMR tone firmware
built from the original patch and installed by the user. The new change is
restricted to conventional P25 Phase 1 simplex.

## Using the feature after a successful build

On the radio, open Settings > Signaling tones, scroll down to Start preset and
press OK to cycle:

| Preset | DMR start | FM start | Pattern |
|---|---|---|---|
| Default | Original behavior (Talk permit tone switch) | Original behavior (silent) | Stock |
| APX-style | Speaker | Speaker | 1150 Hz 50 ms, pause 20 ms, 1450 Hz 50 ms, pause 20 ms, 1750 Hz 50 ms |
| XTS-style | Speaker | Speaker | 1500 Hz 40 ms, pause 20 ms, 1500 Hz 40 ms, pause 20 ms, 1500 Hz 40 ms |
| Off | Off | Off | Silent |

The two patterns are original approximations inspired by radio permit alerts,
not exact Motorola tones or recordings. Neither preset requests an on-air copy.
They share the existing Settings > Sound > tone volume and per-channel no-beep
behavior. The Default selection respects the preexisting DMR Talk permit tone
switch; the explicit Speaker selection uses the custom signaling path instead.

Selecting any preset replaces the existing start steps and both FM/DMR start
output settings in one write. It does not change end or idle steps. Re-edit
start outputs or steps to make a custom pattern; the preset row then reads
Custom. A codeplug that contains its own start-tone record can override the
selection when imported. The original 32-byte record and key are unchanged;
no new settings fields, channel records or scan algorithm changes were added.

The DM32 board flags require the existing FM/DMR local start tone to play
before voice key-up. DMR uses the existing permit hold, after admission.
FM is a local pre-key cue, not a confirmation of repeater or trunk access.

Conventional P25 Phase 1 simplex now uses the same local start chain, when
the FM Start tone is set to Speaker. The radio checks transmit permissions
and provider readiness before playing, then waits until the speaker and
its queue are clear for 60 ms before preparing and keying the P25 modem.
A queue remaining busy at 1.5 seconds refuses the request. Release PTT
during the cue to cancel; a retune cancels as well. No-beep, Default and
Off keep the original P25 start. Split-frequency and trunked P25, Phase II,
NXDN and YSF are unchanged. No new P25 end or idle tone. This is a local
cue only, not a network grant; wait for the TX indicator before speaking.
It does not override RX-only or existing transmit restrictions.

## Build on the existing fork

Use the companion patch on your already-cloned GitHub fork so the Git history
and gitlinks to pinned submodules are retained. A downloaded GitHub archive
contains empty submodule directories and cannot bootstrap the pinned dependencies.
Do not create a new repository from this ZIP.

1. In the existing clone, confirm a clean working tree and the starting
   commit `e487c76a` with `git rev-parse --short HEAD`. Create a separate
   branch with `git switch -c tactical-light-p25`.
2. Run `git apply --check /path/to/RadioFoundry_Tactical_Light_P25_Simplex.patch`.
3. Run `git apply /path/to/RadioFoundry_Tactical_Light_P25_Simplex.patch`.
4. Review the diff with `git diff --stat`, then stage, commit and push the
   changes to your fork (not upstream).
5. In GitHub, choose Actions > Release > Run workflow, choose your modified
   Tactical Light branch, and click Run workflow. This is the existing manual
   Full-only build, with extra signal-tone, radio-feature and P25 regression tests.
6. Wait for the workflow to pass. Under that run, download the
   Tactical-Light-DM32-Full artifact. Use the manifest and checksums.
   A successful build should contain a codec-free DM32 BIN, not a satellite build.

Do not flash if the build, tests, stack check or checksums fail. Use the
RadioFoundry supported installation procedure preserving the existing codec,
bootloader and calibration. Back up the working firmware and codeplug first.
See README_TACTICAL_SLATE.md and docs/user/02-installing.md.

## Verification and limitations

Follow-up host checks passed: radioCoreTestP25 (7509), radioCoreTestP25T
(7538), radioCoreTestP25NoCodec (4), radioCoreTestP25T2 (37),
radioCoreTest (7164), radioFeaturesTest (1701). New checks cover APX/XTS
key-up delay, local audio blocks, cancellation, inhibit changes, stuck
speaker queue, no-beep, Default, Off, split frequency and RX-only.
The previous FM/DMR revision was successfully built and both presets
were confirmed working by the user. The new P25 behavior has not been
tested on a physical radio; no RF transmission was attempted. The
modified target binary was not built locally because the source archive
omits pinned dependency trees and the C-SKY compiler is unavailable.
The GitHub workflow must pass before flashing. Test only on permitted
simplex channels; independently verify voice audio, cue isolation,
PTT release, scan and codeplug compatibility on RF-A hardware.

The simulated 240x320 menu screenshot is included at
docs/ux/screens/240x320/signaling_start_preset.png in the source ZIP. It is
not a picture of a physical radio. The source change does not alter the
Tactical Light palette or theme preference.


## Optional scan resume after PTT (follow-up to 378c02b3)

Settings > Talk & listen > Scan after TX: Off (default), 0.5, 1, 1.5, 2, 3 or 5 seconds.
Zone scan only: PTT retains the original talk-back behavior and temporarily pauses scanning.
The radio waits for the actual transmission tail and a quiet interval before scanning again.
Incoming calls reset the quiet timer. Back, Scan stop or manual tuning cancels the restart.
Nuisance skips remain active. VFO scan, dual watch, display theme, and codeplug layout are unchanged.
The setting is appended to the existing two-page settings record; older records default to Off.

Use a separate branch from the verified P25 simplex commit 378c02b3.
Host tests exercise FM, DMR and P25 paths; actual RF hardware timing and upgrade/rollback
behavior need confirmation on a DM32 RF-A. Use the existing GitHub release workflow for
the DM32 Full firmware and keep the previously verified firmware and a full radio backup.

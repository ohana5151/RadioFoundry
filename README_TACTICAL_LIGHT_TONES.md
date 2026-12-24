<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 Tactical Light project contributors -->

# Tactical Light: start tone presets

Based on the user-supplied RadioFoundry Tactical Light source archive, Git archive
commit `888b3af3ede72f3d9e6f061492afd14addf802ca`. This is a modified source
candidate, not an official RadioFoundry release and not a flashable binary.
All original license notices are retained.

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
no new settings fields, channel records, scanning or RF code were added.

The DM32 board flags require the existing FM/DMR local start tone to play
before voice key-up. DMR uses the existing permit hold, after admission.
FM is a local pre-key cue, not a confirmation of repeater or trunk access.

P25 conventional Phase I and trunked Phase I use a separate air-mode engine.
Its transmit path prepares voice, switches the speaker state off, keys and
starts the provider; on a trunked channel the voice grant is handled separately
from signaling bursts. The existing local DMR/FM tone engine is not wired
to that path. No P25 modification is included; adding a verified isolated
speaker path would require hardware checks and separate transmit state
changes. Phase II is receive-only in this firmware. There are no changes to
P25, NXDN or YSF reception or transmission.

## Build on the existing fork

Use the companion patch on your already-cloned GitHub fork so the Git history
and gitlinks to pinned submodules are retained. A downloaded GitHub archive
contains empty submodule directories and cannot bootstrap the pinned dependencies.
Do not create a new repository from this ZIP.

1. Check out the Tactical Light branch and confirm the starting commit with
   `git rev-parse HEAD` (expected 888b3af3ede72f3d9e6f061492afd14addf802ca).
2. Run `git apply --check /path/to/RadioFoundry_Tactical_Light_Tones.patch`.
3. Run `git apply /path/to/RadioFoundry_Tactical_Light_Tones.patch`.
4. Review the diff with `git diff --stat`, then stage, commit and push the
   changes to your fork (not upstream).
5. In GitHub, choose Actions > Release > Run workflow, choose your modified
   Tactical Light branch, and click Run workflow. This is the existing manual
   Full-only build, with extra signal-tone and radio-feature tests.
6. Wait for the workflow to pass. Under that run, download the
   Tactical-Light-DM32-Full artifact. Use the manifest and checksums.
   A successful build should contain a codec-free DM32 BIN, not a satellite build.

Do not flash if the build, tests, stack check or checksums fail. Use the
RadioFoundry supported installation procedure preserving the existing codec,
bootloader and calibration. Back up the working firmware and codeplug first.
See README_TACTICAL_SLATE.md and docs/user/02-installing.md.

## Verification and limitations

Host checks: sigToneTest (442 checks); radioFeaturesTest (1701 checks);
radioCoreTest (7164 checks); uiFlowTest and uiFlowTestNoColor; i18n check
(1282 strings, five catalogs). The feature-disabled monochrome UI also compiled; the doc link check found zero
broken links. Hardware has not been tested, and no RF
transmission was attempted. The modified target binary was not built:
the source archive omitted the five pinned dependency trees and the sandbox
does not have csky-elf-gcc. A successful host test is not a flashability
guarantee. Target firmware and stack checks must run in GitHub Actions.

The simulated 240x320 menu screenshot is included at
docs/ux/screens/240x320/signaling_start_preset.png in the source ZIP. It is
not a picture of a physical radio. The source change does not alter the
Tactical Light palette or theme preference.

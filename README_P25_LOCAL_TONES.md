<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
<!-- Copyright (c) 2026 Tactical Light project contributors -->

# Tactical Light: independent P25 simplex signaling tones

This is a source-only modification of the exact RadioFoundry Tactical Light Full
commit `03050daa2981c8252ae866751c35c99a482779a3` supplied by the user.
The base archive is byte-identical to the previously supplied selected-zones source
except for the factory-reset test correction already present in 03050daa. It is not an official release or a tested device image.
The original RadioFoundry authors, licenses, and contributors are retained.

## On the radio

After a successful firmware build and installation, open **Settings > Signaling tones**
and scroll below **Start preset** to **P25 start tone** and **P25 end tone**.
Press OK to cycle each setting independently.

| Choice | Start (speaker only) | End (speaker only) |
|---|---|---|
| Follow FM | Prior behavior: use FM's start chain if its output is Speaker | Not offered |
| Off | Silent | Silent (factory default) |
| Default | Standard local start alert | Standard local end alert |
| APX-style | Original rising alert | Original falling alert |
| XTS-style | Original repeated alert | Original two-note alert |

For example, choose APX-style start and XTS-style end independently.
These are original synthesized approximations, not exact vendor tone recordings.
The cues respect the tone volume and channel no-beep setting. They neither change
FM/DMR settings nor add on-air signaling or network grants. End cues are only played
after a normal, successfully completed simplex transmission; they are omitted on
canceled or refused transmissions. Split-frequency and trunked P25 are unchanged.

Existing settings are preserved: older records read Follow FM for the start and
Off for the end. Both choices use two formerly reserved bytes in the same local
settings record. The codeplug format and the existing FM/DMR records are unchanged.
The current web CPS does not expose the new radio-local P25 preset fields.

The simulated 240x320 menu is shown in
[signaling_p25_tones.png](docs/ux/screens/240x320/signaling_p25_tones.png).

## Build

Keep the previous working branch unchanged. The accompanying incremental patch
is based on the exact Git revision 03050daa2981c8252ae866751c35c99a482779a3 and
does not repeat the factory-reset test correction already in that revision.
The source ZIP does not include pinned third-party Git submodule contents.

Use the existing full Git checkout with pinned dependencies instead of making a new
repository from the ZIP. Create a separate branch from the matching revision.
Check the patch against that branch before applying it.
Follow the existing [build instructions](docs/dev/building.md) or the fork's manual
Full release workflow. The target build and stack checks must pass before considering
installation.

## Validation

The host regression suite verifies the two independent menu settings, the original
FM/DMR records, start cancellation, end only after successful dekey, a rapid
subsequent PTT, no-beep and split-frequency behavior, RX-only refusal, flash save,
reload and factory reset. The radio runs simulated tests only; no radio was connected
to or transmitted by the tests.

| Host test | Result |
|---|---|
| radioCoreTest | 7,169 checks passed |
| radioCoreTestP25 | 7,594 checks passed |
| radioCoreTestP25T | 7,623 checks passed |
| radioCoreTestP25T2 | 37 checks passed |
| radioCoreTestP25NoCodec | 4 checks passed |
| radioFeaturesTest | 1,728 checks passed |
| radioFeaturesTestMultiZone | 1,827 checks passed |
| sigToneTest | 442 checks passed |
| settingsTest | Passed |
| uiFlowTest, uiFlowTestNoColor, uiFlowTestMultiZone | Passed |
| i18n | 1,297 strings, five catalogs checked |

The local environment does not have the pinned C-SKY cross-compiler or dependency
submodule contents. No target BIN, hardware test, or target memory/stack result
is claimed. The user's existing firmware and full backup remain unchanged.

With signaling tones disabled, the modified production C files passed host
syntax checks. The general host radio-core test cannot run in that configuration:
its pre-existing signaling test directly references fields compiled out by the
switch. A target build with that switch disabled has not been verified.

<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# Optional multi-zone receive scan

Base: `ohana5151/RadioFoundry`, branch `tactical-light-scan-rx`, commit
`f12f8e9fc8da98ed7206f379d5d8edab65947991` (source archive supplied by the user).

## Using the feature

In a build with `CONFIG_SCAN_MULTI_ZONE=y`, go to **Settings > Talk & listen > Scan scope** and choose
**Current zone** (the default), **All zones**, or **Selected zones**. Choose **Choose scan zones**
from the same menu, highlight each named zone and press OK to turn it On or Off. Back exits the
list; selections are saved automatically. Start scan in the usual way. At least one zone must be
selected for Selected zones to start scanning. Multi-zone scan visits the eligible programmed
zones in order, starting after the present channel. It uses the same receive scan engine and
channel exclusions as current-zone scanning, and deduplicates by codeplug channel number. Temporary
nuisance skips apply across zones. The scope uses two settings flag bits, and the selected-zone bitmap extends the settings record
by 12 bytes; older records load with no selected zones. No codeplug-format change is required.
Local zone insertion and deletion remap selections using the existing edit journal. If the zone
order changes through an external codeplug editor or replacement, review the checklist before
scanning because the stored selections refer to zone indices.

Both multi-zone scopes are for receive monitoring. PTT ends the scan and returns to the original zone/channel,
refusing that press rather than keying on a scanned channel. Neither multi-zone scope uses Scan after TX; the existing
current-zone setting and behavior are unchanged. Scan after RX still applies to all scan scopes.
Both RX and TX delays retain the original 0.5, 1, 1.5, 2, 3, 5, and 10 second choices
(default 5 s, with Off additionally available for TX). Explicit Stop or Stay here leaves the displayed channel
selected, while Cancel restores the starting zone/channel. VFO scan and dual watch are unchanged.
Mixed-frequency FM/digital checks remain local to the tuned zone, as in the original scanner.
Current-zone scanning retains its original behavior.

## Build in a full checkout

The GitHub branch source ZIP does not contain the external Git submodule contents. Use a full checkout
of the base commit with its pinned submodules, then apply the accompanying patch. Do not mix this patch
with the older firmware binary or another revision without reviewing the changes.

```sh
git clone --branch tactical-light-scan-rx --recurse-submodules https://github.com/ohana5151/RadioFoundry.git
cd RadioFoundry
git checkout f12f8e9fc8da98ed7206f379d5d8edab65947991
git submodule update --init --recursive
git apply --check /path/to/RadioFoundry-scan-rx-selected-zones.patch
git apply /path/to/RadioFoundry-scan-rx-selected-zones.patch
```

Follow [the project's build instructions](docs/dev/building.md) to install its pinned C-SKY toolchain and
dependencies. The board's default enables the feature; an explicit build is:

```sh
make BOARD=dm32 CONFIG_SCAN_MULTI_ZONE=y
make BOARD=dm32 size
make BOARD=dm32 stack-check
```

The normal build target produces `build/dm32/rfoundry_dm32.bin`, its ELF/map and related release output
as described by the project's build instructions. Build without the option using
`make BOARD=dm32 CONFIG_SCAN_MULTI_ZONE=n BUILD=build/dm32-no-multizone`.

## Validation

The host compiler successfully built the radio-feature tests with the feature enabled and disabled.
The test executable with the feature enabled passed 1,827 checks, including cross-zone traversal,
deduplication, saved scope, power-on position, priority, temporary skipping across zones, receive
hold, exact origin restoration, PTT refusal, an empty zone, no eligible next channel, selected-only
traversal, an empty selection, RX delay of 10 seconds during selected-zone scanning, and the full
10-second TX restart delay in Current zone.
The existing feature-disabled tests passed 1,728 checks; the no-dual-watch tests passed 1,355.
The UI flow test with the feature enabled passed 4,279 flows and the screen crawls; with it
disabled, 4,239 flows passed. Both builds exercise menu selection of the 10-second RX and TX delays.
The settings and zone editing tests passed, including saved selection persistence, migration from
older records, and local zone edit remapping. All five translation catalogs passed the
internationalization check.

Run the targeted tests again with:

```sh
make -C tests/host radioFeaturesTestMultiZone radioFeaturesTest radioFeaturesTestNoDual uiFlowTestMultiZone uiFlowTest settingsTest zoneEditTest
(cd tests/host && ./radioFeaturesTestMultiZone && ./radioFeaturesTest && ./radioFeaturesTestNoDual && ./uiFlowTestMultiZone && ./uiFlowTest && ./settingsTest && ./zoneEditTest)
```

The multi-zone scan tracking bitmaps take 256 bytes, plus small cursor fields; selected zones
add a 10-byte snapshot and a 12-byte persistent-settings extension. Actual target flash and RAM usage and
task stack depth must be confirmed by the target linker, build and stack checks. No cross-compiled image
was produced: the C-SKY compiler and submodule contents were not available in the editing environment.
No physical radio was connected or tested. Do not flash an unverified build; retain your known-working
firmware and codeplug backup and follow the project's hardware verification procedures.

All original license and copyright notices are retained. The source is licensed under the project's
MIT license; third-party material retains its own notices. See LICENSE, AUTHORS and LICENSES/.

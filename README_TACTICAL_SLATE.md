<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 Tactical Slate project contributors -->

# Tactical Light for RadioFoundry DM-32UV Full

A distinct, optional radio display style based on RadioFoundry commit
`99a4c0cace69e3ec2d2b6df007ba3fdb3f9c5778` (2026-12-23).
Not an official RadioFoundry release. For use in a separate fork branch.

## Select the theme

After building and installing a verified DM32 Full image, open Settings > Display >
Theme and cycle to Tactical Light. Set Highlight color to Default for the pale gray
selection, and Filled status bar to On for the neutral gray status strip.
The original Dark, Light, High contrast and Night themes remain available.
The new theme is optional and Dark is still the firmware's default preference.

The white background and black primary text leave the channel name prominent at idle.
This alternative replaces the custom Tactical Slate theme; the original Slate ZIP remains separate.
RX/TX, scanning, warnings, menu navigation, dual watch and digital call handling
use the existing RadioFoundry UI and radio core. No codeplug format, RF behavior,
band limits, bootloader or codec changes are included. The choice is saved using
a reserved settings bit; older firmware sees the Dark fallback, and the record
size and crash-report contact and sound bits are unchanged.

## Build

The source overlay must be applied to the exact commit above (not the
donttellmeimcute firmware). Keep all the original source, licenses and submodules.
The replacement Release workflow is manual-only and builds only the DM32 Full
image, without the stock AMBE codec. Select this branch in Actions > Release >
Run workflow. If the official C-SKY image is inaccessible to a fork, the workflow
builds the pinned toolchain from source, which may take an hour or longer.

A successful build produces an Actions artifact (not a published release)
with a codec-free firmware BIN, its JSON manifest, checksums and license notices.
No physical radio testing has been performed. Do not flash source ZIPs, patches,
or an image that has not successfully built and passed the checks.
Back up your codeplug and working firmware using RadioFoundry's supported tools.
Use the official local-file installation procedure for the DM32, with codec
preservation enabled; do not overwrite the bootloader or calibration data.
See the repository's docs/user/02-installing.md and docs/dev/codec.md.

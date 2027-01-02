<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
<!-- Copyright (c) 2026 Tactical Light project contributors -->

# Experimental UI preference profile

The opt-in `CONFIG_SETTINGS_PROFILE` feature extends the existing cable debug link with a versioned,
allowlisted profile. The normal settings ring and codeplug formats remain unchanged. No channel, contact,
radio identity, key material, calibration, network settings, or arbitrary memory range can be supplied to
the command.

`DL_CMD_SETTINGS_PROFILE` accepts a single byte, 0, to read the profile, or byte 1 followed by a profile to
apply its selected groups. The normal debug link status byte precedes any read result. Version 2 is 18 bytes:

| Bytes | Field |
|---|---|
| 0 | Version 2 |
| 1 | Group mask: display (1), key timing (2), microphone gain (4), talkgroup label order (8), backlight timer (16) |
| 2-5 | Display theme, brightness, accent and strip bits, large text and hint bits |
| 6-11 | Auto-lock seconds, long press milliseconds, repeat milliseconds; unsigned little endian |
| 12 | Microphone gain |
| 13 | Talkgroup name first (1) or number first (0) |
| 14-17 | Backlight dim seconds, off seconds; unsigned little endian |

A read returns mask 31. Backlight timers must match a choice from **Settings > Display > Backlight Dim/Off**:
0/0 means always on, 5/20, 10/40, 30/120, 60/240 or 120/480 means dim then off, and 10/0, 30/0,
60/0 or 120/0 means dim without switching off. A read returns 65535/65535 when there is no suitable saved
timer. This pair cannot be written. The destination must already have a valid saved timer, too. The write never
initializes the shared radio settings record or changes its validity flag. The talkgroup label setting changes
only its display bit, preserving the other bits of the underlying byte.

The version 2 editor refuses version 1 files and responses. Export new profiles after installing matched firmware
and editor versions. A version 1 firmware cannot interpret a version 2 write.

A write rejects an empty or unknown mask, wrong schema or length, and invalid values in selected groups
before changing anything. The write merges named preferences using their field
and bit masks, not an opaque settings payload. The command refuses a remote link, unavailable or foreign
storage, a settings hold, or a pending storage claim; writes require the idle state and a successful baseline
flush. A failed save attempts to restore the selected old values; a refused command is not proof of durable
rollback. The existing settings ring performs persistence. The user restarts the radio manually afterward.

The editor saves a JSON file with a board ID, firmware Git ID and the named preferences, without a chip UID.
On import it validates the file, asks which groups to apply, rechecks the connected radio's UID and reported
board and Git ID, downloads a destination backup, writes, and checks the selected values on readback.
The Git ID is not a cryptographic fingerprint of the installed firmware; matching firmware images are required.
The feature is experimental until the target build, storage failure paths and on-device startup are tested.

See [Settings store and safe flash writes](settings-store.md) for persistence and
[The Codeplug Editor](../dev/codeplug-editor.md) for the transport used by this feature.

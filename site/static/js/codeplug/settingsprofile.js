// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Tactical Light project contributors
import { CMD } from "../flasher/link.js";
export const GROUPS = { display: 1, keys: 2, microphone: 4, labels: 8, backlight: 16 };
const format = "rfoundry-ui-preferences/2";
const fields = {
	display: { theme: [0, 8], brightness: [10, 100], accent: [0, 15], flags: [0, 3] },
	keys: { autoLock: [0, 3600], longPress: [200, 3000, 0], repeat: [40, 1000, 0] },
	microphone: { gain: [0, 10] },
	labels: { nameFirst: [0, 1] },
	backlight: { dimSeconds: [0, 120, 65535], offSeconds: [0, 480, 65535] },
};
export function backlightAvailable(p) {
	const { dimSeconds: dim, offSeconds: off } = p.preferences.backlight;
	return dim === 0 ? off === 0 : [5, 10, 30, 60, 120].includes(dim) &&
		(off === dim * 4 || (dim !== 5 && off === 0));
}
const keysAre = (obj, keys) => obj && typeof obj === "object" && !Array.isArray(obj) &&
	Object.keys(obj).length === keys.length && keys.every(k => Object.hasOwn(obj, k));
export function validateProfile(p) {
	if (!keysAre(p, ["format", "board", "firmware", "preferences"]) || p.format !== format ||
		typeof p.board !== "string" || !/^[\w.-]{1,40}$/.test(p.board) ||
		typeof p.firmware !== "string" || !/^[a-f0-9]{7,40}$/i.test(p.firmware) ||
		!keysAre(p.preferences, Object.keys(GROUPS))) throw Error("Invalid preference profile.");
	for (const [group, spec] of Object.entries(fields)) {
		const v = p.preferences[group];
		if (!keysAre(v, Object.keys(spec))) throw Error("Unknown or missing preference field.");
		for (const [key, [lo, hi, special]] of Object.entries(spec)) {
			const n = v[key];
			if (!Number.isInteger(n) || (n !== special && (n < lo || n > hi))) throw Error("Preference value out of range.");
		}
	}
	const { dimSeconds, offSeconds } = p.preferences.backlight;
	if (!backlightAvailable(p) && !(dimSeconds === 65535 && offSeconds === 65535))
		throw Error("Invalid backlight timer combination.");
	return p;
}
export function decodeProfile(b, board, firmware) {
	if (b.length !== 18 || b[0] !== 2 || b[1] !== 31) throw Error("Unsupported preference response.");
	const d = new DataView(b.buffer, b.byteOffset, b.byteLength);
	return validateProfile({ format, board, firmware, preferences: {
		display: { theme: b[2], brightness: b[3], accent: b[4], flags: b[5] },
		keys: { autoLock: d.getUint16(6, true), longPress: d.getUint16(8, true), repeat: d.getUint16(10, true) },
		microphone: { gain: b[12] },
		labels: { nameFirst: b[13] },
		backlight: { dimSeconds: d.getUint16(14, true), offSeconds: d.getUint16(16, true) },
	} });
}
export function encodeProfile(p, mask) {
	validateProfile(p);
	if (!Number.isInteger(mask) || mask < 1 || mask > 31) throw Error("Select a preference group.");
	if ((mask & GROUPS.backlight) && !backlightAvailable(p))
		throw Error("Save a backlight timer on the source radio and export again.");
	const b = new Uint8Array(18), d = new DataView(b.buffer);
	const { display, keys, microphone, labels, backlight } = p.preferences;
	b.set([2, mask, display.theme, display.brightness, display.accent, display.flags]);
	d.setUint16(6, keys.autoLock, true); d.setUint16(8, keys.longPress, true); d.setUint16(10, keys.repeat, true);
	b[12] = microphone.gain;
	b[13] = labels.nameFirst;
	d.setUint16(14, backlight.dimSeconds, true);
	d.setUint16(16, backlight.offSeconds, true);
	return b;
}
export async function readProfile(link, board, firmware) {
	return decodeProfile(await link.request(CMD.SETTINGS_PROFILE, Uint8Array.of(0)), board, firmware);
}
export async function writeProfile(link, p, mask, board, firmware) {
	if (p.board !== board || p.firmware !== firmware) throw Error("The radio and profile must use the same board and firmware build.");
	const b = encodeProfile(p, mask);
	const result = await link.request(CMD.SETTINGS_PROFILE, Uint8Array.of(1, ...b));
	if (result.length) throw Error("Unexpected write response.");
	const read = await readProfile(link, board, firmware);
	for (const [name, bit] of Object.entries(GROUPS)) {
		if ((mask & bit) && Object.keys(fields[name]).some(k => read.preferences[name][k] !== p.preferences[name][k]))
			throw Error("Preference readback did not match. Restore the destination backup.");
	}
	return read;
}

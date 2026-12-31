// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Tactical Light project contributors
import { test } from "node:test";
import assert from "node:assert/strict";
import { encodeProfile, decodeProfile, writeProfile, validateProfile } from "../static/js/codeplug/settingsprofile.js";
const board = "dm32", firmware = "7c0ed0a3";
const bytes = Uint8Array.of(1, 7, 4, 80, 5, 3, 0x58, 2, 0x84, 3, 80, 0, 8);
const profile = decodeProfile(bytes, board, firmware);
test("wire profile round trip and group selection", () => {
	assert.deepEqual(encodeProfile(profile, 7), bytes);
	assert.equal(encodeProfile(profile, 2)[1], 2);
});
test("unknown fields, invalid values and wrong masks refused", () => {
	assert.throws(() => validateProfile({...profile, privateKey: "secret"}));
	assert.throws(() => encodeProfile({...profile, preferences: {...profile.preferences,
		display: {...profile.preferences.display, brightness: 101}}}, 7));
	assert.throws(() => encodeProfile(profile, 8));
	assert.throws(() => decodeProfile(bytes.slice(0,12), board, firmware));
});
test("wrong firmware refused before any command", async () => {
	let calls = 0;
	await assert.rejects(writeProfile({request: async () => { calls++; }}, profile, 7, board, "deadbeef"));
	assert.equal(calls, 0);
});
test("readback verified and mismatch refused", async () => {
	const calls = [];
	const link = {request: async (cmd, payload) => {
		calls.push([cmd, payload]);
		return payload[0] === 1 ? new Uint8Array() : bytes;
	}};
	await writeProfile(link, profile, 7, board, firmware);
	assert.equal(calls.length, 2);
	const wrong = {...profile, preferences: {...profile.preferences, microphone: {gain: 1}}};
	await assert.rejects(writeProfile(link, wrong, 4, board, firmware));
});

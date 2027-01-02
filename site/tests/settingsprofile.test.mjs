// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Tactical Light project contributors
import { test } from "node:test";
import assert from "node:assert/strict";
import { encodeProfile, decodeProfile, writeProfile, validateProfile, backlightAvailable, languageAvailable } from "../static/js/codeplug/settingsprofile.js";
const board = "test-board", firmware = "abcdef12";
const bytes = Uint8Array.of(3, 255, 4, 80, 5, 3, 0x58, 2, 0x84, 3, 80, 0, 8, 1, 60, 0, 0, 0, 0x73, 0x65, 1, 0);
const profile = decodeProfile(bytes, board, firmware);
test("wire profile round trip and group selection", () => {
	assert.deepEqual(encodeProfile(profile, 255), bytes);
	assert.equal(encodeProfile(profile, 2)[1], 2);
});
test("unknown fields, invalid values and wrong masks refused", () => {
	assert.throws(() => validateProfile({...profile, privateKey: "secret"}));
	assert.throws(() => encodeProfile({...profile, preferences: {...profile.preferences,
		display: {...profile.preferences.display, brightness: 101}}}, 255));
	assert.throws(() => encodeProfile(profile, 256));
	assert.throws(() => decodeProfile(bytes.slice(0,12), board, firmware));
});
test("wrong firmware refused before any command", async () => {
	let calls = 0;
	await assert.rejects(writeProfile({request: async () => { calls++; }}, profile, 255, board, "deadbeef"));
	assert.equal(calls, 0);
});
test("readback verified and mismatch refused", async () => {
	const calls = [];
	const link = {request: async (cmd, payload) => {
		calls.push([cmd, payload]);
		return payload[0] === 1 ? new Uint8Array() : bytes;
	}};
	await writeProfile(link, profile, 255, board, firmware);
	assert.equal(calls.length, 2);
	const wrong = {...profile, preferences: {...profile.preferences, microphone: {gain: 1}}};
	await assert.rejects(writeProfile(link, wrong, 4, board, firmware));
});
test("new groups, menu-only timers, and older profile rejection", () => {
	for (let mask = 1; mask <= 255; mask++) assert.equal(encodeProfile(profile, mask)[1], mask);
	const old = Uint8Array.of(1, 7, 4, 80, 5, 3, 0x58, 2, 0x84, 3, 80, 0, 8);
	assert.throws(() => decodeProfile(old, board, firmware));
	assert.throws(() => validateProfile({...profile, format: "rfoundry-ui-preferences/1"}));
	assert.throws(() => encodeProfile({...profile, preferences: {...profile.preferences,
		labels: {nameFirst: 2}}}, 8));
	assert.throws(() => encodeProfile({...profile, preferences: {...profile.preferences,
		backlight: {dimSeconds: 5, offSeconds: 0}}}, 16));
	const unavailable = bytes.slice();
	unavailable.fill(255, 14, 18);
	const p = decodeProfile(unavailable, board, firmware);
	assert.equal(backlightAvailable(p), false);
	assert.throws(() => encodeProfile(p, 16));
	assert.equal(encodeProfile(p, 8)[1], 8);
});
test("timer and label mismatch refused after readback", async () => {
	const link = {request: async (cmd, payload) => payload[0] === 1 ? new Uint8Array() : bytes};
	const wrongTimer = {...profile, preferences: {...profile.preferences,
		backlight: {dimSeconds: 10, offSeconds: 40}}};
	await assert.rejects(writeProfile(link, wrongTimer, 16, board, firmware));
	const wrongLabel = {...profile, preferences: {...profile.preferences, labels: {nameFirst: 0}}};
	await assert.rejects(writeProfile(link, wrongLabel, 8, board, firmware));
});
test("language codes, independent selections and previous profile rejection", () => {
	assert.equal(profile.preferences.language.code, "es");
	for (const code of ["default", "en", "es", "it", "fr", "pt", "zh"]) {
		const p = {...profile, preferences: {...profile.preferences, language: {code}}};
		assert.equal(decodeProfile(encodeProfile(p, 255), board, firmware).preferences.language.code, code);
	}
	const oldV2 = bytes.slice(0, 18); oldV2[0] = 2; oldV2[1] = 31;
	assert.throws(() => decodeProfile(oldV2, board, firmware));
	assert.throws(() => validateProfile({...profile, format: "rfoundry-ui-preferences/2"}));
	for (const code of ["zz", "e", "", 0, null]) {
		const p = {...profile, preferences: {...profile.preferences, language: {code}}};
		assert.throws(() => encodeProfile(p, 32));
	}
	const unavailable = bytes.slice(); unavailable.fill(255, 18, 20);
	const p = decodeProfile(unavailable, board, firmware);
	assert.equal(languageAvailable(p), false);
	assert.throws(() => encodeProfile(p, 32));
	assert.equal(encodeProfile(p, 64)[1], 64);
	assert.throws(() => encodeProfile({...profile, preferences: {...profile.preferences, alias: {show: 2}}}, 64));
	assert.throws(() => encodeProfile({...profile, preferences: {...profile.preferences, messageTone: {enabled: 2}}}, 128));
});
test("new preferences are verified individually after write", async () => {
	const link = {request: async (cmd, payload) => payload[0] === 1 ? new Uint8Array() : bytes};
	for (const [group, value, mask] of [
		["language", {code: "en"}, 32], ["alias", {show: 0}, 64], ["messageTone", {enabled: 1}, 128]
	]) {
		const wrong = {...profile, preferences: {...profile.preferences, [group]: value}};
		await assert.rejects(writeProfile(link, wrong, mask, board, firmware));
	}
});

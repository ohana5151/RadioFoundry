// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Tactical Light project contributors
// Signaling tones (sigtone.h)
#include <string.h>
#include "radio/sigtone.h"
#include "radio/beep.h"
#include "hal_audio.h"
#include "config.h"

#if CONFIG_SIG_TONES

#define RAMP_SAMPLES	16	// 2 ms, as beep.c: no clicks

// Pitches follow the beeps' (beep.c): a sequence reads as the same family of sounds
static const beep_seg_t s_permit[] = { { 1600, 50 }, { 0, 40 }, { 1600, 50 } };
static const beep_seg_t s_end[] = { { 1200, 50 }, { 0, 30 }, { 900, 70 } };

// Original short radio alert patterns, not recordings or exact vendor tones.
// All fit the DMR pre-key hold, including a short audio lead-in.
static const sig_rec_t start_apx = {
	SIG_OUT_LOCAL, SIG_OUT_LOCAL, { 1150, 0, 1450, 0, 1750 }, { 5, 2, 5, 2, 5 }
};
static const sig_rec_t start_xts = {
	SIG_OUT_LOCAL, SIG_OUT_LOCAL, { 1500, 0, 1500, 0, 1500 }, { 4, 2, 4, 2, 4 }
};
// These four match the project's approved original audio previews.
static const sig_rec_t start_mototrbo = {
	SIG_OUT_LOCAL, SIG_OUT_LOCAL, { 1660, 0, 1980 }, { 4, 2, 6 }
};
static const sig_rec_t start_saber = {
	SIG_OUT_LOCAL, SIG_OUT_LOCAL, { 1380, 0, 1160 }, { 4, 3, 7 }
};
static const sig_rec_t start_classic = {
	SIG_OUT_LOCAL, SIG_OUT_LOCAL, { 1550 }, { 10 }
};
static const sig_rec_t start_kenwood = {
	SIG_OUT_LOCAL, SIG_OUT_LOCAL, { 1280, 0, 1920 }, { 6, 3, 9 }
};

bool sig_start_preset(sig_rec_t *r, int32_t preset)
{
	switch (preset) {
	case SIG_PRESET_DEFAULT:
		memset(r, 0, sizeof *r);
		return true;
	case SIG_PRESET_APX:
		*r = start_apx;
		return true;
	case SIG_PRESET_XTS:
		*r = start_xts;
		return true;
	case SIG_PRESET_MOTOTRBO:
		*r = start_mototrbo;
		return true;
	case SIG_PRESET_SABER:
		*r = start_saber;
		return true;
	case SIG_PRESET_CLASSIC:
		*r = start_classic;
		return true;
	case SIG_PRESET_KENWOOD:
		*r = start_kenwood;
		return true;
	case SIG_PRESET_OFF:
		memset(r, 0, sizeof *r);
		r->dmr = r->fm = SIG_OUT_OFF;
		return true;
	default:
		return false;
	}
}

sig_preset_t sig_start_preset_get(const sig_rec_t *r)
{
	sig_rec_t p;
	for (int32_t i = SIG_PRESET_DEFAULT; i < SIG_PRESET_COUNT; i++) {
		if (!sig_start_preset(&p, i))
			continue;
		if (p.dmr == r->dmr && p.fm == r->fm &&
		    memcmp(p.hz, r->hz, sizeof p.hz) == 0 &&
		    memcmp(p.ms10, r->ms10, sizeof p.ms10) == 0)
			return (sig_preset_t)i;
	}
	return SIG_PRESET_CUSTOM;
}

#if CONFIG_P25
// Original local end alerts, distinct from the rising/repeated start patterns.
static const beep_seg_t p25_end_apx[] = { { 1750, 50 }, { 0, 20 }, { 1450, 50 }, { 0, 20 }, { 1150, 50 } };
static const beep_seg_t p25_end_xts[] = { { 1500, 40 }, { 0, 20 }, { 1100, 60 } };
static const beep_seg_t p25_end_mototrbo[] = { { 1330, 60 } };
static const beep_seg_t p25_end_saber[] = { { 1160, 70 }, { 0, 20 }, { 850, 60 } };
static const beep_seg_t p25_end_classic[] = { { 1020, 40 }, { 0, 20 }, { 1020, 40 } };
static const beep_seg_t p25_end_kenwood[] = { { 1280, 110 } };

uint8_t sig_p25_chain(uint8_t preset, sig_event_t ev, beep_seg_t out[SIG_STEPS])
{
	if (preset == P25_TONE_DEFAULT) {
		const beep_seg_t *src = ev == SIG_EV_BEGIN ? s_permit : s_end;
		uint8_t n = ev == SIG_EV_BEGIN ? sizeof s_permit / sizeof s_permit[0] : sizeof s_end / sizeof s_end[0];
		memcpy(out, src, n * sizeof *out);
		return n;
	}
	const sig_rec_t *r;
	const beep_seg_t *src;
	uint8_t n;
#define PICK_TONE(name) r = &start_##name; src = p25_end_##name; n = sizeof p25_end_##name / sizeof p25_end_##name[0]
	switch (preset) {
	case P25_TONE_APX: PICK_TONE(apx); break;
	case P25_TONE_XTS: PICK_TONE(xts); break;
	case P25_TONE_MOTOTRBO: PICK_TONE(mototrbo); break;
	case P25_TONE_SABER: PICK_TONE(saber); break;
	case P25_TONE_CLASSIC: PICK_TONE(classic); break;
	case P25_TONE_KENWOOD: PICK_TONE(kenwood); break;
	default: return 0;
	}
#undef PICK_TONE
	if (ev == SIG_EV_BEGIN)
		return sig_chain(r->hz, r->ms10, ev, out);
	memcpy(out, src, n * sizeof *out);
	return n;
}
#endif

// The outputs a record may hold: what the menu offers (an end of reception has no air copy), so a value the radio
// would change reads as absent instead
static bool rec_out_ok(uint8_t out, sig_event_t ev)
{
	return out == sig_out_clean(out, ev);
}

// Byte offsets of step i's frequency and length in a record (the first SIG_REC_BASE steps as in the first version)
static unsigned rec_hz(unsigned i)
{
	return i < SIG_REC_BASE ? 2u + 2u * i : 2u + 3u * SIG_REC_BASE + 2u * (i - SIG_REC_BASE);
}

static unsigned rec_ms(unsigned i)
{
	return i < SIG_REC_BASE ? 2u + 2u * SIG_REC_BASE + i : 2u + 3u * SIG_REC_BASE + 2u * (SIG_STEPS - SIG_REC_BASE) + (i - SIG_REC_BASE);
}

bool sig_rec_decode(const uint8_t *v, int len, sig_event_t ev, sig_rec_t *r)
{
	uint8_t b[SIG_REC_LEN] = { 0 };
	if (len < 1) {
		return false;
	}
	memcpy(b, v, (unsigned)len < SIG_REC_LEN ? (unsigned)len : SIG_REC_LEN);
	r->dmr = b[0];
	r->fm = b[1];
	for (unsigned i = 0; i < SIG_STEPS; i++) {
		r->hz[i] = (uint16_t)(b[rec_hz(i)] | b[rec_hz(i) + 1] << 8);
		r->ms10[i] = b[rec_ms(i)];
		if (r->hz[i] > SIG_HZ_MAX || r->hz[i] % SIG_HZ_UNIT != 0 || r->ms10[i] > SIG_MAX_MS / SIG_MS_UNIT) {
			return false;
		}
	}
	return rec_out_ok(r->dmr, ev) && rec_out_ok(r->fm, ev);
}

void sig_rec_encode(const sig_rec_t *r, uint8_t out[SIG_REC_LEN])
{
	out[0] = r->dmr;
	out[1] = r->fm;
	for (unsigned i = 0; i < SIG_STEPS; i++) {
		out[rec_hz(i)] = (uint8_t)(r->hz[i] & 0xFFu);
		out[rec_hz(i) + 1] = (uint8_t)(r->hz[i] >> 8);
		out[rec_ms(i)] = r->ms10[i];
	}
}

uint8_t sig_chain(const uint16_t hz[SIG_STEPS], const uint8_t ms10[SIG_STEPS], sig_event_t ev,
		  beep_seg_t out[SIG_STEPS])
{
	uint32_t left = SIG_MAX_MS;
	uint8_t m = 0;
	for (uint8_t i = 0; i < SIG_STEPS && ms10[i] != 0 && left != 0; i++) {
		uint32_t ms = (uint32_t)ms10[i] * SIG_MS_UNIT;
		out[m].hz = hz[i] > SIG_HZ_MAX ? SIG_HZ_MAX : hz[i];
		out[m].ms = (uint16_t)(ms > left ? left : ms);
		left -= out[m].ms;
		m++;
	}
	if (m != 0) {
		return m;
	}
	const beep_seg_t *src = ev == SIG_EV_BEGIN ? s_permit : s_end;
	m = ev == SIG_EV_BEGIN ? sizeof(s_permit) / sizeof(s_permit[0]) : sizeof(s_end) / sizeof(s_end[0]);
	memcpy(out, src, m * sizeof(beep_seg_t));
	return m;
}

#endif

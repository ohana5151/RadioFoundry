// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Tactical Light project contributors
// Explicit, versioned UI preference subset. No settings_t bytes are serialized.
#ifndef RFOUNDRY_SETTINGS_PROFILE_H
#define RFOUNDRY_SETTINGS_PROFILE_H
#include "settings/settings.h"

#define PROFILE_VERSION 3u
#define PROFILE_SIZE 22u
#define PROFILE_DISPLAY 1u
#define PROFILE_KEYS 2u
#define PROFILE_MIC 4u
#define PROFILE_LABELS 8u
#define PROFILE_BACKLIGHT 16u
#define PROFILE_LANGUAGE 32u
#define PROFILE_ALIAS 64u
#define PROFILE_MESSAGE_TONE 128u
#define PROFILE_ALL 255u
#define PROFILE_TIMER_UNAVAILABLE 0xFFFFu
#define PROFILE_LANGUAGE_UNAVAILABLE 0xFFFFu

static inline uint16_t profile_u16(const uint8_t *p)
{
	return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static inline void profile_put16(uint8_t *p, uint16_t v)
{
	p[0] = (uint8_t)v;
	p[1] = (uint8_t)(v >> 8);
}
// Only the combinations offered by Settings > Display > Backlight Dim/Off.
static inline bool profile_backlight_valid(uint16_t dim, uint16_t off)
{
	if (dim == 0)
		return off == 0;
	if (dim != 5 && dim != 10 && dim != 30 && dim != 60 && dim != 120)
		return false;
	return off == dim * 4u || (dim != 5 && off == 0);
}
static inline bool profile_backlight_stored(const settings_t *s)
{
	// Never initialize rs_stored: that would also activate unrelated radio settings.
	return s->rs_stored == 1 && profile_backlight_valid(s->rs_backlight_dim_s, s->rs_backlight_off_s);
}
// The settings store keeps two ISO 639-1 letters (or zero for the build default).
// Reject languages not compiled in, using the same feature switches as LANG_LIST.
static inline bool profile_language_valid(uint16_t code)
{
	switch (code) {
	case 0:
	case ('e' << 8) | 'n':
		return true;
	case ('e' << 8) | 's':
		return CONFIG_LANG_ES != 0;
	case ('i' << 8) | 't':
		return CONFIG_LANG_IT != 0;
	case ('f' << 8) | 'r':
		return CONFIG_LANG_FR != 0;
	case ('p' << 8) | 't':
		return CONFIG_LANG_PT != 0;
	case ('z' << 8) | 'h':
		return CONFIG_LANG_ZH != 0;
	default:
		return false;
	}
}
static inline uint16_t profile_language(const settings_t *s)
{
	return (uint16_t)(((uint16_t)(uint8_t)s->lang[0] << 8) | (uint8_t)s->lang[1]);
}
static inline void settings_profile_read(const settings_t *s, uint8_t *p)
{
	p[0] = PROFILE_VERSION;
	p[1] = PROFILE_ALL;
	p[2] = settings_theme(s);
	p[3] = s->brightness >= 10 && s->brightness <= 100 ? s->brightness : 100;
	p[4] = s->accent & (SETTINGS_ACCENT_COLOR | SETTINGS_ACCENT_PLAIN);
	p[5] = s->ui_flags & (SETTINGS_UI_LARGE_TEXT | SETTINGS_UI_HINTS);
	profile_put16(p + 6, s->auto_lock_s);
	profile_put16(p + 8, s->long_press_ms);
	profile_put16(p + 10, s->repeat_ms);
	p[12] = s->mic_gain;
	p[13] = (s->updown_home & SETTINGS_HOME_LABEL_FIRST) != 0;
	bool stored = profile_backlight_stored(s);
	profile_put16(p + 14, stored ? s->rs_backlight_dim_s : PROFILE_TIMER_UNAVAILABLE);
	profile_put16(p + 16, stored ? s->rs_backlight_off_s : PROFILE_TIMER_UNAVAILABLE);
	uint16_t language = profile_language(s);
	profile_put16(p + 18, profile_language_valid(language) ? language : PROFILE_LANGUAGE_UNAVAILABLE);
	p[20] = (s->ui_flags & SETTINGS_UI_ALIAS) != 0;
	p[21] = (s->ui_flags & SETTINGS_UI_MESSAGE_TONE) != 0;
}
static inline bool settings_profile_valid(const uint8_t *p, size_t n)
{
	if (n != PROFILE_SIZE || p[0] != PROFILE_VERSION || !p[1])
		return false;
	if ((p[1] & PROFILE_DISPLAY) &&
	    (p[2] > SETTINGS_THEME_MAX || p[3] < 10 || p[3] > 100 || p[4] > 15 || p[5] > 3))
		return false;
	uint16_t lock = profile_u16(p + 6), press = profile_u16(p + 8), repeat = profile_u16(p + 10);
	if ((p[1] & PROFILE_KEYS) &&
	    (lock > 3600 || (press && (press < 200 || press > 3000)) ||
	     (repeat && (repeat < 40 || repeat > 1000))))
		return false;
	if ((p[1] & PROFILE_MIC) && p[12] > 10)
		return false;
	if ((p[1] & PROFILE_LABELS) && p[13] > 1)
		return false;
	if ((p[1] & PROFILE_BACKLIGHT) && !profile_backlight_valid(profile_u16(p + 14), profile_u16(p + 16)))
		return false;
	if ((p[1] & PROFILE_LANGUAGE) && !profile_language_valid(profile_u16(p + 18)))
		return false;
	if ((p[1] & PROFILE_ALIAS) && p[20] > 1)
		return false;
	return !(p[1] & PROFILE_MESSAGE_TONE) || p[21] <= 1;
}
static inline bool settings_profile_apply(settings_t *s, const uint8_t *p, size_t n)
{
	if (!settings_profile_valid(p, n) ||
	    ((p[1] & PROFILE_BACKLIGHT) && !profile_backlight_stored(s)) ||
	    ((p[1] & PROFILE_LANGUAGE) && !profile_language_valid(profile_language(s))))
		return false;
	if (p[1] & PROFILE_DISPLAY) {
		settings_set_display_theme(s, p[2]);
		s->brightness = p[3];
		s->accent = (uint8_t)((s->accent & ~15u) | p[4]);
		s->ui_flags = (uint8_t)((s->ui_flags & ~3u) | p[5]);
	}
	if (p[1] & PROFILE_KEYS) {
		s->auto_lock_s = profile_u16(p + 6);
		s->long_press_ms = profile_u16(p + 8);
		s->repeat_ms = profile_u16(p + 10);
	}
	if (p[1] & PROFILE_MIC)
		s->mic_gain = p[12];
	if (p[1] & PROFILE_LABELS)
		s->updown_home = (uint8_t)((s->updown_home & ~SETTINGS_HOME_LABEL_FIRST) |
					 (p[13] ? SETTINGS_HOME_LABEL_FIRST : 0));
	if (p[1] & PROFILE_BACKLIGHT) {
		s->rs_backlight_dim_s = profile_u16(p + 14);
		s->rs_backlight_off_s = profile_u16(p + 16);
	}
	if (p[1] & PROFILE_LANGUAGE) {
		uint16_t language = profile_u16(p + 18);
		s->lang[0] = (char)(language >> 8);
		s->lang[1] = (char)(language & 0xFFu);
	}
	if (p[1] & PROFILE_ALIAS)
		s->ui_flags = (uint8_t)((s->ui_flags & ~SETTINGS_UI_ALIAS) | (p[20] ? SETTINGS_UI_ALIAS : 0));
	if (p[1] & PROFILE_MESSAGE_TONE)
		s->ui_flags = (uint8_t)((s->ui_flags & ~SETTINGS_UI_MESSAGE_TONE) |
					 (p[21] ? SETTINGS_UI_MESSAGE_TONE : 0));
	return true;
}
#endif

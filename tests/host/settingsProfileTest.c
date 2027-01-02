// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Copyright (c) 2026 Tactical Light project contributors
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "settings/settings_profile.h"
int main(void)
{
	settings_t source = { 0 }, dest;
	memset(&dest, 0xA5, sizeof(dest));
	dest.updown_home &= (uint8_t)~SETTINGS_HOME_LABEL_FIRST;
	dest.lang[0] = 'e';
	dest.lang[1] = 'n';
	dest.rs_stored = 1;
	dest.rs_backlight_dim_s = 30;
	dest.rs_backlight_off_s = 120;
	source.brightness = 80;
	source.accent = 5;
	source.ui_flags = 3 | SETTINGS_UI_ALIAS;
#if CONFIG_LANG_ES
	source.lang[0] = 'e';
	source.lang[1] = 's';
#endif
	source.auto_lock_s = 600;
	source.long_press_ms = 900;
	source.repeat_ms = 80;
	source.mic_gain = 8;
	source.rs_stored = 1;
	source.rs_backlight_dim_s = 60;
	source.rs_backlight_off_s = 0;
	source.updown_home = SETTINGS_HOME_LABEL_FIRST;
	settings_set_display_theme(&source, SETTINGS_THEME_MAX);
	uint8_t p[PROFILE_SIZE];
	settings_profile_read(&source, p);
	assert(settings_profile_valid(p, sizeof(p)));
	const settings_t original = dest;
	// Every combination of groups must preserve all unselected bytes and packed bits.
	for (unsigned mask = 1; mask <= PROFILE_ALL; ++mask) {
		dest = original;
		settings_t expected = original;
		p[1] = (uint8_t)mask;
		if (mask & PROFILE_DISPLAY) {
			settings_set_display_theme(&expected, SETTINGS_THEME_MAX);
			expected.brightness = 80;
			expected.accent = 0xA5;
			expected.ui_flags = 0xA7;
		}
		if (mask & PROFILE_KEYS) {
			expected.auto_lock_s = 600;
			expected.long_press_ms = 900;
			expected.repeat_ms = 80;
		}
		if (mask & PROFILE_MIC)
			expected.mic_gain = 8;
		if (mask & PROFILE_LABELS)
			expected.updown_home |= SETTINGS_HOME_LABEL_FIRST;
		if (mask & PROFILE_BACKLIGHT) {
			expected.rs_backlight_dim_s = 60;
			expected.rs_backlight_off_s = 0;
		}
		if (mask & PROFILE_LANGUAGE) {
			expected.lang[0] = source.lang[0];
			expected.lang[1] = source.lang[1];
		}
		if (mask & PROFILE_ALIAS)
			expected.ui_flags |= SETTINGS_UI_ALIAS;
		if (mask & PROFILE_MESSAGE_TONE)
			expected.ui_flags &= (uint8_t)~SETTINGS_UI_MESSAGE_TONE;
		assert(settings_profile_apply(&dest, p, sizeof(p)));
		assert(!memcmp(&expected, &dest, sizeof(dest)));
	}
	settings_t before = dest;
	p[1] = PROFILE_DISPLAY; p[3] = 10; p[12] = 255;
	assert(settings_profile_apply(&dest, p, sizeof(p)));
	before.brightness = 10;
	assert(!memcmp(&before, &dest, sizeof(dest)));
	p[1] = PROFILE_ALL;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	assert(!settings_profile_apply(&dest, p, sizeof(p)-1));
	p[12] = 5; p[1] = 0;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[1] = PROFILE_ALL; p[0] = 2;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	// Invalid selected new fields must not apply even preceding, valid fields.
	settings_profile_read(&source, p);
	p[13] = 2;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[13] = 0;
	profile_put16(p + 16, 10);
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	// Unavailable source timers are marked and can never be written.
	source.rs_stored = 0;
	settings_profile_read(&source, p);
	assert(profile_u16(p + 14) == PROFILE_TIMER_UNAVAILABLE);
	assert(profile_u16(p + 16) == PROFILE_TIMER_UNAVAILABLE);
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[1] = PROFILE_LABELS; p[13] = 0;
	assert(settings_profile_apply(&dest, p, sizeof(p)));
	before.updown_home &= (uint8_t)~SETTINGS_HOME_LABEL_FIRST;
	assert(!memcmp(&before, &dest, sizeof(dest)));
	// A destination with an inactive or non-menu radio settings record refuses the entire write.
	source.rs_stored = 1;
	settings_profile_read(&source, p);
	dest.rs_stored = 0; before = dest;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	dest.rs_stored = 1; dest.rs_backlight_off_s = 17; before = dest;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	assert(profile_backlight_valid(0, 0));
	assert(profile_backlight_valid(5, 20));
	assert(profile_backlight_valid(120, 480));
	assert(!profile_backlight_valid(5, 0));
	assert(!profile_backlight_valid(65535, 65535));
	// A valid source and destination can use the language group independently.
	dest = original;
	settings_profile_read(&source, p);
	p[1] = PROFILE_LANGUAGE;
	before = dest;
	before.lang[0] = source.lang[0]; before.lang[1] = source.lang[1];
	assert(settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&dest, &before, sizeof(dest)));
	// Every language follows its real compile switch. Unknown and partial codes are rejected.
	assert(profile_language_valid(0));
	assert(profile_language_valid(('e' << 8) | 'n'));
	assert(profile_language_valid(('e' << 8) | 's') == (CONFIG_LANG_ES != 0));
	assert(profile_language_valid(('i' << 8) | 't') == (CONFIG_LANG_IT != 0));
	assert(profile_language_valid(('f' << 8) | 'r') == (CONFIG_LANG_FR != 0));
	assert(profile_language_valid(('p' << 8) | 't') == (CONFIG_LANG_PT != 0));
	assert(profile_language_valid(('z' << 8) | 'h') == (CONFIG_LANG_ZH != 0));
	assert(!profile_language_valid(('x' << 8) | 'x'));
	assert(!profile_language_valid('e' << 8));
	assert(!profile_language_valid(PROFILE_LANGUAGE_UNAVAILABLE));
#if !CONFIG_LANG_ES
	profile_put16(p + 18, ('e' << 8) | 's');
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&dest, &before, sizeof(dest)));
#endif
	p[1] = PROFILE_ALL;
	profile_put16(p + 18, ('x' << 8) | 'x');
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&dest, &before, sizeof(dest)));
	settings_profile_read(&source, p);
	p[20] = 2;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[20] = 0; p[21] = 2;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&dest, &before, sizeof(dest)));
	// Export an unreadable/unsupported stored locale as unavailable, not a silent default.
	source.lang[0] = 'x'; source.lang[1] = 'x';
	settings_profile_read(&source, p);
	assert(profile_u16(p + 18) == PROFILE_LANGUAGE_UNAVAILABLE);
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[1] = PROFILE_MESSAGE_TONE;
	before.ui_flags &= (uint8_t)~SETTINGS_UI_MESSAGE_TONE;
	assert(settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&dest, &before, sizeof(dest)));
	// Destination with unsupported stored locale refuses the entire selected write.
	source.lang[0] = 'e'; source.lang[1] = 'n';
	settings_profile_read(&source, p);
	dest.lang[0] = 'x'; dest.lang[1] = 'x'; before = dest;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&dest, &before, sizeof(dest)));
	puts("settingsProfileTest passed");
}

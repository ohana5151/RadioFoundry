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
	dest.rs_stored = 1;
	dest.rs_backlight_dim_s = 30;
	dest.rs_backlight_off_s = 120;
	source.brightness = 80;
	source.accent = 5;
	source.ui_flags = 3;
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
	p[12] = 5; p[1] = 32;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[1] = PROFILE_ALL; p[0] = 1;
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
	puts("settingsProfileTest passed");
}

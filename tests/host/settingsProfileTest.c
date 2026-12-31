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
	source.brightness = 80;
	source.accent = 5;
	source.ui_flags = 3;
	source.auto_lock_s = 600;
	source.long_press_ms = 900;
	source.repeat_ms = 80;
	source.mic_gain = 8;
	settings_set_display_theme(&source, SETTINGS_THEME_MAX);
	uint8_t p[PROFILE_SIZE];
	settings_profile_read(&source, p);
	assert(settings_profile_valid(p, sizeof(p)));
	settings_t expected = dest;
	settings_set_display_theme(&expected, SETTINGS_THEME_MAX);
	expected.brightness = 80; expected.accent = 0xA5; expected.ui_flags = 0xA7;
	expected.auto_lock_s = 600; expected.long_press_ms = 900; expected.repeat_ms = 80; expected.mic_gain = 8;
	assert(settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&expected, &dest, sizeof(dest)));
	settings_t before = dest;
	p[1] = PROFILE_DISPLAY; p[3] = 10; p[12] = 255;
	assert(settings_profile_apply(&dest, p, sizeof(p)));
	before.brightness = 10;
	assert(!memcmp(&before, &dest, sizeof(dest)));
	p[1] = PROFILE_ALL;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	assert(!settings_profile_apply(&dest, p, sizeof(p)-1));
	p[12] = 5; p[1] = 8;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	p[1] = PROFILE_ALL; p[0] = 2;
	assert(!settings_profile_apply(&dest, p, sizeof(p)));
	assert(!memcmp(&before, &dest, sizeof(dest)));
	puts("settingsProfileTest passed");
}

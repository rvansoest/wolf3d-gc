#include <stdio.h>
#include <string.h>
#include "gc_settings.h"

#define FILENAME "gc.cfg"
#define MAGIC    "WGC1"

gc_settings_t gc_settings = { 1, 3, 0, 0, 0, 1, 0, 0, GC_480I };

void GC_SettingsLoad(void)
{
	char magic[4];
	gc_settings_t s = gc_settings;
	FILE *f = fopen(FILENAME, "rb");
	if (!f)
		return;
	if (fread(magic, 1, 4, f) == 4 && !memcmp(magic, MAGIC, 4) && fread(&s, 1, sizeof(s), f) >= 6 &&
	    s.turnspeed >= 1 && s.turnspeed <= GC_TURN_STEPS)
	{
		s.modern = !!s.modern, s.smooth = !!s.smooth, s.scanlines = !!s.scanlines, s.crt = !!s.crt;
		s.rumble = !!s.rumble, s.hires = !!s.hires, s.showfps = !!s.showfps;
		if (s.video >= GC_VIDEO_MODES)
			s.video = GC_480I;
		gc_settings = s;
	}
	fclose(f);
}

void GC_SettingsSave(void)
{
	FILE *f = fopen(FILENAME, "wb");
	if (!f)
		return;
	fwrite(MAGIC, 1, 4, f);
	fwrite(&gc_settings, sizeof(gc_settings), 1, f);
	fclose(f);
}

/* Entry point: mount the SD card, run the engine from /apps/wolf3d (game data, config, saves). */
#include <fat.h>
#include <gccore.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "gc_exit.h"
#include <SDL.h>
#include "gc_video.h"
#include "gc_settings.h"

#ifndef GAME_DIR
#define GAME_DIR "/apps/wolf3d"
#endif

int wolf_main(int argc, char *argv[]);

static char game_path[64];

static bool exists(const char *name)
{
	FILE *f = fopen(name, "rb");
	if (f)
		fclose(f);
	return f != NULL;
}

/* libfat names the card device depending on the slot: try all variants */
static bool enter_game_dir(void)
{
	static const char *const roots[] = { "", "sd:", "carda:", "cardb:", "sda:", "fat:" };
	for (unsigned i = 0; i < sizeof(roots) / sizeof(roots[0]); i++) {
		snprintf(game_path, sizeof(game_path), "%s" GAME_DIR, roots[i]);
		if (chdir(game_path) != 0)
			continue;
		static const char *const probe[] = { "vswap.wl6", "VSWAP.WL6", "vswap.wl1", "VSWAP.WL1", "vswap.wl3",
		                                     "VSWAP.WL3", "vswap.sod", "VSWAP.SOD", "vswap.sdm", "VSWAP.SDM" };
		for (unsigned n = 0; n < sizeof(probe) / sizeof(probe[0]); n++)
			if (exists(probe[n]))
				return true;
	}
	return false;
}

int main(void)
{
	gc_exit_install();
	static const char *args[] = { "wolf3d", "--configdir", game_path, "--res", "320", "200",
	                              /* digitized sounds are converted up front: 44.1 kHz does not fit in 24 MB */
	                              "--samplerate", "22050", NULL };

	GC_VideoInit();
	PAD_Init();
	SDL_SetMainReady();
	printf("\n\n  Wolfenstein 3D for GameCube\n\n");

	if (!fatInitDefault())
		GC_Fatal("No SD card found.");
	if (!enter_game_dir())
		GC_Fatal("Copy your game data files (*.WL6, *.WL1 or *.SOD) to " GAME_DIR);
	remove("wolf3d.log");
	GC_Trace(game_path);
	GC_SettingsLoad();
	if (gc_settings.hires) {
		args[4] = "640";
		args[5] = "400";
	}

	return wolf_main(sizeof(args) / sizeof(args[0]) - 1, const_cast<char **>(args));
}

/* gc_exit.c - see gc_exit.h. A plain exit() ends up in the GameCube's own menu (PicoBoot only loads on a cold
 * start), so start autoexec.dol, boot.dol, ipl.dol or swiss*.dol from the root of the SD card instead. Without one
 * of those, or if it can't be started, the normal exit follows. What happened is in exit.log in the game folder. */
#include <dirent.h>
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "dolload.h"
#include "gc_exit.h"

void dlog(const char *msg)
{
	FILE *f = fopen("exit.log", "a");
	if (!f)
		return;
	fprintf(f, "%s\n", msg);
	fclose(f);
}

void dol_before_jump(void)
{
	/* flush the saves: libfat names the card device depending on the slot */
	static const char *const names[] = {"sd", "carda", "cardb", "sda", "fat"};
	for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		fatUnmount(names[i]);
}

static void to_loader(void)
{
	static const char *const usual[] = {"/autoexec.dol", "/boot.dol", "/ipl.dol"};
	static char path[80];
	struct stat st;
	path[0] = 0;
	for (int i = 0; i < 3 && !path[0]; i++)
		if (!stat(usual[i], &st))
			snprintf(path, sizeof path, "%s", usual[i]);
	DIR *d = path[0] ? NULL : opendir("/");
	if (d) {
		struct dirent *e;
		while ((e = readdir(d))) {
			size_t l = strlen(e->d_name);
			if (l > 4 && !strncasecmp(e->d_name, "swiss", 5) && !strcasecmp(e->d_name + l - 4, ".dol")) {
				snprintf(path, sizeof path, "/%.70s", e->d_name);
				break;
			}
		}
		closedir(d);
	}
	if (!path[0])
		return;
	dol_launch(path);   /* only returns if it couldn't start it */
	dlog("starting the loader failed");
}

void gc_exit_install(void)
{
	atexit(to_loader);
}

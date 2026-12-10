/* dolload.h - starting another .dol from the SD card.
 * From CubeMusic (https://github.com/emukidid/cubemusic), MIT, Copyright (c) 2016 emukidid; see THIRD_PARTY_NOTICES.md. */
#pragma once
/* Loads and starts the .dol. Only returns (-1) if something went wrong before the point of no return. */
int dol_launch(const char *path);
/* gc_exit.c: flushes the SD card just before the jump */
void dol_before_jump(void);
void dlog(const char *msg);

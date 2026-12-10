/* GameCube specific options (Control menu), stored in gc.cfg next to the game files. */
#ifndef GC_SETTINGS_H
#define GC_SETTINGS_H
#ifdef __cplusplus
extern "C" {
#endif
#define GC_TURN_STEPS 5
enum { GC_480I, GC_240P, GC_240P_1TO1, GC_VIDEO_MODES };
typedef struct {
	unsigned char modern;    /* twin stick controls */
	unsigned char turnspeed; /* 1..GC_TURN_STEPS */
	unsigned char smooth, scanlines, crt;
	unsigned char rumble;
	/* added later: older gc.cfg files are shorter and keep the defaults */
	unsigned char hires;     /* 640x400 instead of 320x200, applied at the next start */
	unsigned char showfps;
	unsigned char video;     /* GC_480I, GC_240P (fills 4:3) or GC_240P_1TO1 (200 lines, black bars) */
} gc_settings_t;
extern gc_settings_t gc_settings;
void GC_SettingsLoad(void);
void GC_SettingsSave(void);
#ifdef __cplusplus
}
#endif
#endif

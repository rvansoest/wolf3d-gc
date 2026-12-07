/* GameCube specific options (Control menu), stored in gc.cfg next to the game files. */
#ifndef GC_SETTINGS_H
#define GC_SETTINGS_H
#ifdef __cplusplus
extern "C" {
#endif
#define GC_TURN_STEPS 5
typedef struct {
	unsigned char modern;    /* twin stick controls */
	unsigned char turnspeed; /* 1..GC_TURN_STEPS */
	unsigned char smooth, scanlines, crt;
	unsigned char rumble;
	/* added later: older gc.cfg files are shorter and keep the defaults */
	unsigned char hires;     /* 640x400 instead of 320x200, applied at the next start */
	unsigned char showfps;
} gc_settings_t;
extern gc_settings_t gc_settings;
void GC_SettingsLoad(void);
void GC_SettingsSave(void);
#ifdef __cplusplus
}
#endif
#endif

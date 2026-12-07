/* GameCube controller input, all four ports combined. */
#ifndef GC_PAD_H
#define GC_PAD_H
#ifdef __cplusplus
extern "C" {
#endif
/* bits of GC_PadButtons(); GC_A / GC_B are also select / back in the menus */
enum { GC_A = 1, GC_B = 2, GC_X = 4, GC_Y = 8, GC_L = 16, GC_R = 32, GC_START = 64, GC_Z = 128 };
#define GC_NUM_BUTTONS 8
int  GC_PadButtons(void);
/* main stick or D-pad, -128..127, x right, y down (menus and classic controls) */
void GC_PadDelta(int *dx, int *dy);
/* twin stick play: move = main stick, turn = C-stick */
void GC_PadTwin(int *strafe, int *forward, int *turn);
/* D-pad direction for direct weapon selection: 0 up, 1 right, 2 down, 3 left, -1 none */
int  GC_PadDpad(void);
void GC_Rumble(int milliseconds);
void GC_RumbleUpdate(void); /* once per frame: stops the motors when the time is up */
#ifdef __cplusplus
}
#endif
#endif

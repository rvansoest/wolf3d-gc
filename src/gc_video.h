/* Own video output: the engine's ARGB screen surface (320x200 or 640x400) goes straight to a double buffered YUY2 XFB.
 * Until the first frame the XFB is a text console, which shows the startup steps and fatal errors. */
#ifndef GC_VIDEO_H
#define GC_VIDEO_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void GC_VideoInit(void);
void GC_Present(const uint32_t *argb, int pitch_bytes, int width, int height);
/* the 3D view: straight from the 8 bit buffer, palette is 256 x {r, g, b, a} */
void GC_PresentIndexed(const uint8_t *pixels, int pitch_bytes, int width, int height, const uint8_t *palette);
/* measurements for the FPS counter */
uint32_t GC_Micros(void);
extern uint32_t gc_present_us;        /* conversion time of the last frame, without waiting */
extern volatile uint32_t gc_sound_us; /* time spent in the OPL emulator, running total */
void GC_Trace(const char *msg);               /* on screen and appended to wolf3d.log */
void GC_Fatal(const char *msg) __attribute__((noreturn));
#ifdef __cplusplus
}
#endif
#endif

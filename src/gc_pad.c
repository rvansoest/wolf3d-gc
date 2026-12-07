#include <ogc/lwp_watchdog.h>
#include <ogc/pad.h>
#include "gc_pad.h"
#include "gc_settings.h"

#define DEADZONE     16
#define STICK_MAX    72
#define CSTICK_MAX   62
#define TRIGGER_HELD 80 /* L/R react well before the click at the bottom */

static u16 held(void)
{
	u16 h = 0;
	PAD_ScanPads();
	for (int i = 0; i < PAD_CHANMAX; i++)
		h |= PAD_ButtonsHeld(i);
	return h;
}

int GC_PadButtons(void)
{
	static const struct { u16 pad; int bit; } map[] = {
		{ PAD_BUTTON_A, GC_A }, { PAD_BUTTON_B, GC_B }, { PAD_BUTTON_X, GC_X }, { PAD_BUTTON_Y, GC_Y },
		{ PAD_TRIGGER_L, GC_L }, { PAD_TRIGGER_R, GC_R }, { PAD_BUTTON_START, GC_START }, { PAD_TRIGGER_Z, GC_Z },
	};
	u16 h = held();
	int res = 0;
	for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); i++)
		if (h & map[i].pad)
			res |= map[i].bit;
	for (int i = 0; i < PAD_CHANMAX; i++) {
		if (PAD_TriggerL(i) > TRIGGER_HELD) res |= GC_L;
		if (PAD_TriggerR(i) > TRIGGER_HELD) res |= GC_R;
	}
	return res;
}

static int axis(int v, int max)
{
	if (v > -DEADZONE && v < DEADZONE)
		return 0;
	/* start at zero just outside the dead zone, so small movements stay small */
	v = (v > 0 ? v - DEADZONE : v + DEADZONE) * 127 / (max - DEADZONE);
	return v > 127 ? 127 : v < -127 ? -127 : v;
}

void GC_PadDelta(int *dx, int *dy)
{
	u16 h = held();
	int x = 0, y = 0;
	for (int i = 0; i < PAD_CHANMAX; i++) {
		int sx = axis(PAD_StickX(i), STICK_MAX), sy = -axis(PAD_StickY(i), STICK_MAX);
		if (sx) x = sx;
		if (sy) y = sy;
	}
	if (h & PAD_BUTTON_LEFT) x = -127;
	if (h & PAD_BUTTON_RIGHT) x = 127;
	if (h & PAD_BUTTON_UP) y = -127;
	if (h & PAD_BUTTON_DOWN) y = 127;
	*dx = x;
	*dy = y;
}

void GC_PadTwin(int *strafe, int *forward, int *turn)
{
	held(); /* scan */
	int x = 0, y = 0, t = 0;
	for (int i = 0; i < PAD_CHANMAX; i++) {
		int sx = axis(PAD_StickX(i), STICK_MAX), sy = -axis(PAD_StickY(i), STICK_MAX);
		int cx = axis(PAD_SubStickX(i), CSTICK_MAX);
		if (sx) x = sx;
		if (sy) y = sy;
		if (cx) t = cx;
	}
	*strafe = x;
	*forward = y;
	*turn = t;
}

int GC_PadDpad(void)
{
	u16 h = held();
	return h & PAD_BUTTON_UP ? 0 : h & PAD_BUTTON_RIGHT ? 1 : h & PAD_BUTTON_DOWN ? 2 : h & PAD_BUTTON_LEFT ? 3 : -1;
}

static u64 rumble_end;

static void motors(u32 cmd)
{
	for (int i = 0; i < PAD_CHANMAX; i++)
		PAD_ControlMotor(i, cmd);
}

void GC_Rumble(int milliseconds)
{
	if (!gc_settings.rumble)
		return;
	u64 end = gettime() + millisecs_to_ticks(milliseconds);
	if (!rumble_end)
		motors(PAD_MOTOR_RUMBLE);
	if (end > rumble_end)
		rumble_end = end;
}

void GC_RumbleUpdate(void)
{
	if (rumble_end && gettime() >= rumble_end) {
		rumble_end = 0;
		motors(PAD_MOTOR_STOP_HARD);
	}
}

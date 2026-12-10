/* gc_exit.h - after quitting the game, start the loader again (cubiboot, Swiss) instead of the GameCube menu. */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void gc_exit_install(void);   /* call first thing in main(): atexit handlers run in reverse order, so this one runs last */
#ifdef __cplusplus
}
#endif

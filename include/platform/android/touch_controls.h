#ifndef GUARD_PLATFORM_SHARED_TOUCH_CONTROLS_H
#define GUARD_PLATFORM_SHARED_TOUCH_CONTROLS_H

#include <SDL.h>
#include "gba/types.h"

void TouchControls_Init(void);
void TouchControls_Clear(void);
void TouchControls_RendererLost(void);

/* Returns TRUE if the event was handled by the touch overlay.
 * When touch controls are enabled and an overlay menu is open, rising edges
 * dispatch menu navigation keys via OverlayMenu_HandleKeyDown(). */
bool32 TouchControls_HandleEvent(const SDL_Event *event, SDL_Window *window, SDL_Renderer *renderer, u32 *fullScreenFlags);

/* Returns the currently held GBA button bitmask (A_BUTTON, B_BUTTON, DPAD_*, etc.). */
u16 TouchControls_GetGbaKeyMask(void);

/* Draws the semi-translucent touch overlay when gUserSettings.touchControls is TRUE. */
void TouchControls_Render(SDL_Renderer *renderer);

#endif /* GUARD_PLATFORM_SHARED_TOUCH_CONTROLS_H */

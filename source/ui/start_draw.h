#ifndef GAUGEBOY_START_DRAW_H
#define GAUGEBOY_START_DRAW_H

/*
 * The first screens (3DS only), mockup docs/mockups/start-v1.html: the startup
 * safety notice (brief: not for use by the driver while driving). Drawn with the
 * UI kit before the app starts; main.c falls back to text if the kit can't start.
 */

/* Draws both screens once. pulse: 0.35 - 1, the tap ring's brightness. */
void start_draw(const char *version, float pulse);

#endif

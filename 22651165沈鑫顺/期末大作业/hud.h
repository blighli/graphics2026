#ifndef HUD_H
#define HUD_H
#include "flight.h"
#include "resources.h"
void drawHud(const Flight *flight, GLuint atlas, int width, int height, int view, int paused, int help);
#endif

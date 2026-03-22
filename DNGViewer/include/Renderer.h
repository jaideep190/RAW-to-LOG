// Renderer.h
#pragma once
#include "App.h"
void PaintAll(HWND hwnd);
void DrawToolbar(Graphics& g, int winW);
void DrawViewport(Graphics& g, int x, int y, int w, int h);
void DrawFilmstrip(Graphics& g, int winW, int stripY);
void DrawDropdowns(Graphics& g);
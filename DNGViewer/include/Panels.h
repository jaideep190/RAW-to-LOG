// Panels.h
#pragma once
#include "App.h"

void DrawLeftPanel(Graphics& g, int panelH);
void HandleLeftPanelClick(int mx, int my);
void HandleLeftPanelMouseMove(int mx, int my, bool lbDown);
void HandleLeftPanelMouseUp();
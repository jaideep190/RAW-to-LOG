// Export.h
#pragma once
#include "App.h"

enum class ExportFormat { PNG, TIFF };
void ExportCurrent(HWND hwnd, ExportFormat fmt);
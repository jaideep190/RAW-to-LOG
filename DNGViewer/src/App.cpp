#include "App.h"

std::vector<ImageEntry> g_images;
int                     g_selected = -1;
Quality                 g_quality = Quality::Half;
std::mutex              g_mutex;
HWND                    g_hwnd = nullptr;
ULONG_PTR               g_gdiplusToken = 0;

bool g_ddQualOpen = false;
RECT g_ddQualBtnRc = {};
RECT g_ddQualHalf = {};
RECT g_ddQualFull = {};

bool g_ddLogOpen = false;
RECT g_ddLogBtnRc = {};
RECT g_ddLogItemLinear = {};
RECT g_ddLogItemCineon = {};
RECT g_applyLogBtnRc = {};

bool g_ddExportOpen = false;
RECT g_ddExportBtnRc = {};
RECT g_ddExportPNG = {};
RECT g_ddExportTIFF = {};
// ImageProcessor.h
#pragma once
#include "App.h"
#include "LUTs.h"

// Applies exposure + tone curve to linear buffer → 8-bit GDI+ Bitmap
// exposure: stops, e.g. 1.0 = 2x brighter (2^1), -1.0 = half
Bitmap* ApplyTone(const LinearBuf& buf, ToneMode tone, float exposureStops);

// Async: decode + apply tone, store into g_images[index]
void LoadImageAsync(int index, Quality q);
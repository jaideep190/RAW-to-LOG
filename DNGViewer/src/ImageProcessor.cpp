// ImageProcessor.cpp
#include "ImageProcessor.h"
#include "Decoder.h"
#include <thread>
#include <cmath>

Bitmap* ApplyTone(const LinearBuf& buf, ToneMode tone, float exposureStops)
{
    // Pick LUT based on tone mode
    BYTE* lut = (tone == ToneMode::Cineon) ? g_lutLog16 : g_lutGamma16;

    // Exposure gain: Python does img * (2 ** exposure)
    double gain = pow(2.0, (double)exposureStops);

    int w = buf.w, h = buf.h;
    const UINT16* src = buf.data.data();

    Bitmap* dst = new Bitmap(w, h, PixelFormat24bppRGB);
    BitmapData bd;
    Rect rect(0, 0, w, h);
    dst->LockBits(&rect, ImageLockModeWrite, PixelFormat24bppRGB, &bd);
    BYTE* dstData = (BYTE*)bd.Scan0;

    for (int y = 0; y < h; y++) {
        const UINT16* srcRow = src + y * w * 3;
        BYTE* dstRow = dstData + y * bd.Stride;
        for (int x = 0; x < w; x++) {
            // Apply exposure gain, clamp to 16-bit range
            // Matches Python: np.clip(lin * (2**exp), 0, 1)
            int r = (int)(srcRow[x * 3 + 0] * gain);
            int g = (int)(srcRow[x * 3 + 1] * gain);
            int b = (int)(srcRow[x * 3 + 2] * gain);
            if (r > 65535) r = 65535;
            if (g > 65535) g = 65535;
            if (b > 65535) b = 65535;
            // GDI+ 24bpp is BGR
            dstRow[x * 3 + 0] = lut[b];
            dstRow[x * 3 + 1] = lut[g];
            dstRow[x * 3 + 2] = lut[r];
        }
    }

    dst->UnlockBits(&bd);
    return dst;
}

void LoadImageAsync(int index, Quality q)
{
    std::thread([index, q]() {
        bool half = (q == Quality::Half);

        // Snapshot current settings for this image
        ToneMode tone;
        float    exp;
        {
            std::lock_guard<std::mutex> lk(g_mutex);
            if (index >= (int)g_images.size()) return;
            tone = g_images[index].settings.logApplied
                ? g_images[index].settings.tone
                : ToneMode::Linear;
            exp = g_images[index].settings.exposure;

            // Check if cached version matches current settings
            if (half) {
                if (g_images[index].proxyDisplay &&
                    g_images[index].proxyCachedExp == exp &&
                    g_images[index].proxyCachedTone == tone) {
                    InvalidateRect(g_hwnd, nullptr, FALSE);
                    return;
                }
            }
            else {
                if (g_images[index].fullDisplay &&
                    g_images[index].fullCachedExp == exp &&
                    g_images[index].fullCachedTone == tone) {
                    InvalidateRect(g_hwnd, nullptr, FALSE);
                    return;
                }
            }
        }

        LinearBuf linear = DecodeDNGLinear(g_images[index].path, half);
        if (linear.data.empty()) return;

        Bitmap* bmp = ApplyTone(linear, tone, exp);

        {
            std::lock_guard<std::mutex> lk(g_mutex);
            if (half) {
                delete g_images[index].proxyDisplay;
                g_images[index].proxyDisplay = bmp;
                g_images[index].proxyCachedExp = exp;
                g_images[index].proxyCachedTone = tone;
            }
            else {
                delete g_images[index].fullDisplay;
                g_images[index].fullDisplay = bmp;
                g_images[index].fullCachedExp = exp;
                g_images[index].fullCachedTone = tone;
            }
        }
        InvalidateRect(g_hwnd, nullptr, FALSE);
        }).detach();
}
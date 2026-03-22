// Export.cpp
#include "Export.h"
#include "Decoder.h"
#include "ImageProcessor.h"
#include <commdlg.h>
#include <string>

// Save GDI+ Bitmap to file
static bool SaveBitmap(Bitmap* bmp, const std::wstring& path, ExportFormat fmt)
{
    // Get encoder CLSID
    CLSID encoderClsid;
    UINT  num = 0, size = 0;
    GetImageEncodersSize(&num, &size);
    std::vector<BYTE> buf(size);
    ImageCodecInfo* codecs = (ImageCodecInfo*)buf.data();
    GetImageEncoders(num, size, codecs);

    const wchar_t* mimeType = (fmt == ExportFormat::PNG)
        ? L"image/png" : L"image/tiff";

    for (UINT i = 0; i < num; i++) {
        if (wcscmp(codecs[i].MimeType, mimeType) == 0) {
            encoderClsid = codecs[i].Clsid;
            break;
        }
    }

    return bmp->Save(path.c_str(), &encoderClsid, nullptr) == Ok;
}

void ExportCurrent(HWND hwnd, ExportFormat fmt)
{
    if (g_selected < 0) return;

    // File save dialog
    wchar_t path[MAX_PATH] = {};
    OPENFILENAME ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Export Image";

    if (fmt == ExportFormat::PNG) {
        ofn.lpstrFilter = L"PNG File\0*.png\0";
        ofn.lpstrDefExt = L"png";
    }
    else {
        ofn.lpstrFilter = L"TIFF File\0*.tiff\0";
        ofn.lpstrDefExt = L"tiff";
    }

    ofn.Flags = OFN_OVERWRITEPROMPT;
    if (!GetSaveFileName(&ofn)) return;

    // Decode full resolution
    LinearBuf linear = DecodeDNGLinear(g_images[g_selected].path, false);
    if (linear.data.empty()) return;

    ToneMode tone = g_images[g_selected].settings.logApplied
        ? g_images[g_selected].settings.tone
        : ToneMode::Linear;
    float exp = g_images[g_selected].settings.exposure;

    Bitmap* bmp = ApplyTone(linear, tone, exp);
    SaveBitmap(bmp, path, fmt);
    delete bmp;
}
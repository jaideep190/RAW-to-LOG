// Decoder.cpp
#include "Decoder.h"
#include <libraw/libraw.h>

LinearBuf DecodeDNGLinear(const std::wstring& path, bool halfSize)
{
    LinearBuf result;
    LibRaw raw;

    raw.imgdata.params.use_camera_wb = 0;
    raw.imgdata.params.use_auto_wb = 0;
    raw.imgdata.params.no_auto_bright = 1;
    raw.imgdata.params.output_bps = 16;
    raw.imgdata.params.gamm[0] = 1.0;
    raw.imgdata.params.gamm[1] = 1.0;
    raw.imgdata.params.bright = 1.0f;
    raw.imgdata.params.half_size = halfSize ? 1 : 0;
    raw.imgdata.params.output_color = 1;
    raw.imgdata.params.user_flip = 0;

    std::string pathA(path.begin(), path.end());
    if (raw.open_file(pathA.c_str()) != LIBRAW_SUCCESS) return result;
    if (raw.unpack() != LIBRAW_SUCCESS) return result;
    if (raw.dcraw_process() != LIBRAW_SUCCESS) return result;

    libraw_processed_image_t* img = raw.dcraw_make_mem_image();
    if (!img || img->type != LIBRAW_IMAGE_BITMAP) return result;
    if (img->colors != 3 || img->bits != 16) {
        LibRaw::dcraw_clear_mem(img); return result;
    }

    result.w = img->width;
    result.h = img->height;
    int total = result.w * result.h * 3;
    result.data.resize(total);
    memcpy(result.data.data(), (UINT16*)img->data, total * sizeof(UINT16));

    LibRaw::dcraw_clear_mem(img);
    raw.recycle();
    return result;
}
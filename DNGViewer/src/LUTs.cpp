// LUTs.cpp
#include "LUTs.h"
#include <cmath>

BYTE* g_lutGamma16 = nullptr;
BYTE* g_lutLog16 = nullptr;

void BuildLUTs()
{
    g_lutGamma16 = new BYTE[65536];
    g_lutLog16 = new BYTE[65536];

    // Cineon: exact colour-science log_encoding_Cineon
    // black_offset = 10^((95-685)/300)
    const double black_offset = pow(10.0, (95.0 - 685.0) / 300.0);

    for (int i = 0; i < 65536; i++) {
        double lin = i / 65535.0;

        // Gamma 2.2
        g_lutGamma16[i] = (BYTE)(pow(max(lin, 0.0), 1.0 / 2.2) * 255.0 + 0.5);

        // Cineon Log
        double inner = lin * (1.0 - black_offset) + black_offset;
        double y = (685.0 + 300.0 * log10(inner)) / 1023.0;
        g_lutLog16[i] = (BYTE)(max(0.0, min(1.0, y)) * 255.0 + 0.5);
    }
}
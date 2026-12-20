#include "paint.h"

#include <cstring>

namespace paint {

void unpack(const uint8_t* stored, int w, int h, uint8_t* points) {
    for (int y = 0; y < h; y += 4)
        for (int x = 0; x < w; x += 4, stored += 8) {
            uint16_t c[2];
            uint32_t which;
            memcpy(c, stored, 4), memcpy(&which, stored + 4, 4);
            int mix[4][3];
            for (int i = 0; i < 2; i++) {
                const int r = c[i] >> 11, g = c[i] >> 5 & 63, b = c[i] & 31;
                mix[i][0] = r << 3 | r >> 2, mix[i][1] = g << 2 | g >> 4, mix[i][2] = b << 3 | b >> 2;
            }
            for (int k = 0; k < 3; k++) {
                const bool four = c[0] > c[1];
                mix[2][k] = four ? (2 * mix[0][k] + mix[1][k]) / 3 : (mix[0][k] + mix[1][k]) / 2;
                mix[3][k] = four ? (mix[0][k] + 2 * mix[1][k]) / 3 : 0;
            }
            for (int i = 0; i < 16; i++, which >>= 2) {
                uint8_t* p = points + (size_t{1} * (y + i / 4) * w + x + i % 4) * 4;
                for (int k = 0; k < 3; k++) p[k] = static_cast<uint8_t>(mix[which & 3][k]);
                p[3] = 255;
            }
        }
}

}  // namespace paint

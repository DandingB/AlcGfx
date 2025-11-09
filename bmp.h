
#include <cstdio>
#include <cstdlib>
#include <cstdint>

typedef struct {
    uint32_t width;
    uint32_t height;
    uint8_t *pixels; // RGBA8, row-major, origin = top-left
} ImageRGBA8;

bool load_bmp_rgba(const char *path, ImageRGBA8 *out_img);
void free_image(ImageRGBA8 *img);
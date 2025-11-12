#include "bmp.h"

#ifdef __GNUC__
#define clz(x) __builtin_clz(x)
#else
static uint32_t popcnt(uint32_t x)
{
    x -= ((x >> 1) & 0x55555555);
    x = (((x >> 2) & 0x33333333) + (x & 0x33333333));
    x = (((x >> 4) + x) & 0x0f0f0f0f);
    x += (x >> 8);
    x += (x >> 16);
    return x & 0x0000003f;
}
static uint32_t clz(uint32_t x)
{
    x |= (x >> 1);
    x |= (x >> 2);
    x |= (x >> 4);
    x |= (x >> 8);
    x |= (x >> 16);
    return 32 - popcnt(x);
}

#endif

// ---- little-endian readers (portable) ----
static uint16_t rd_u16le(FILE *f) {
    uint8_t b[2];
    if (fread(b,1,2,f)!=2) return 0;
    return (uint16_t)(b[0] | (b[1]<<8));
}
static uint32_t rd_u32le(FILE *f) {
    uint8_t b[4];
    if (fread(b,1,4,f)!=4) return 0;
    return (uint32_t)(b[0] | (b[1]<<8) | (b[2]<<16) | (b[3]<<24));
}
static int32_t rd_s32le(FILE *f) {
    return (int32_t)rd_u32le(f);
}

// ---- core loader ----
bool load_bmp_rgba(const char *path, ImageRGBA8 *out_img) {
    if (!out_img) return false;
    out_img->width = out_img->height = 0;
    out_img->pixels = NULL;

    FILE *f = fopen(path, "rb");
    if (!f) return false;

    // BITMAPFILEHEADER (14 bytes)
    uint16_t sig = rd_u16le(f);
    if (sig != 0x4D42) { // 'BM'
        fclose(f);
        return false;
    }
    (void)rd_u32le(f); // file size (unused)
    (void)rd_u16le(f); // reserved1
    (void)rd_u16le(f); // reserved2
    uint32_t pixel_offset = rd_u32le(f);

    // DIB header (at least 40 bytes)
    uint32_t dib_size = rd_u32le(f);
    if (dib_size < 40) { fclose(f); return false; }

    int32_t  width  = rd_s32le(f);
    int32_t  height = rd_s32le(f);
    uint16_t planes = rd_u16le(f);
    uint16_t bpp    = rd_u16le(f);
    uint32_t comp   = rd_u32le(f); // 0=BI_RGB, 3=BI_BITFIELDS
    uint32_t img_sz = rd_u32le(f); // may be 0 for BI_RGB
    (void)img_sz;
    (void)rd_u32le(f); // x ppm
    (void)rd_u32le(f); // y ppm
    (void)rd_u32le(f); // colors used
    (void)rd_u32le(f); // important colors

    // If DIB header is larger than 40, skip the rest (or read masks if needed)
    uint32_t masks[3] = {0}; // R,G,B masks (optional)
    if (dib_size > 40) {
        // If BI_BITFIELDS and 32bpp, next 12 bytes are masks.
        if (comp == 3 && bpp == 32 && dib_size >= 52) {
            // We've already read 40-4 = 36 bytes after dib_size.
            // Need to read 12 more bytes to get masks.
            masks[0] = rd_u32le(f); // R mask
            masks[1] = rd_u32le(f); // G mask
            masks[2] = rd_u32le(f); // B mask
            // Skip any remaining extra header bytes
            uint32_t read_so_far = 40 + 12;
            if (dib_size > read_so_far) fseek(f, (long)(dib_size - read_so_far), SEEK_CUR);
        } else {
            fseek(f, (long)(dib_size - 40), SEEK_CUR);
        }
    }

    if (planes != 1) { fclose(f); return false; }
    if (!(bpp == 24 || bpp == 32)) { fclose(f); return false; }
    if (!(comp == 0 || comp == 3)) { // only BI_RGB or BI_BITFIELDS
        fclose(f);
        return false;
    }

    bool top_down = false;
    uint32_t w = (uint32_t)((width  < 0) ? -width  : width);
    uint32_t h = (uint32_t)((height < 0) ? -height : height);
    if (height < 0) top_down = true;

    if (w == 0 || h == 0) { fclose(f); return false; }

    // Go to pixel array
    if (fseek(f, (long)pixel_offset, SEEK_SET) != 0) { fclose(f); return false; }

    uint8_t *pixels = (uint8_t*)malloc((size_t)w * h * 4);
    if (!pixels) { fclose(f); return false; }

    // Row sizes
    size_t src_row_bytes;
    size_t src_row_stride;
    if (bpp == 24) {
        src_row_bytes = (size_t)w * 3;
        src_row_stride = (src_row_bytes + 3u) & ~3u; // padded to 4 bytes
    } else { // 32
        src_row_bytes = (size_t)w * 4;
        src_row_stride = src_row_bytes; // already 4-byte aligned
    }

    // For BI_BITFIELDS 32bpp, if masks are not standard, we keep a simple path:
    bool use_masks = (comp == 3 && bpp == 32 &&
                      masks[0] && masks[1] && masks[2]);

    uint8_t *row = (uint8_t*)malloc(src_row_stride);
    if (!row) { free(pixels); fclose(f); return false; }

    for (uint32_t y = 0; y < h; ++y) {
        if (fread(row, 1, src_row_stride, f) != src_row_stride) {
            free(row); free(pixels); fclose(f); return false;
        }
        uint32_t dst_y = top_down ? y : (h - 1 - y);
        uint8_t *dst = pixels + (size_t)dst_y * w * 4;

        if (bpp == 24) {
            const uint8_t *src = row;
            for (uint32_t x = 0; x < w; ++x) {
                uint8_t B = *src++;
                uint8_t G = *src++;
                uint8_t R = *src++;
                *dst++ = R;
                *dst++ = G;
                *dst++ = B;
                *dst++ = 255;
            }
        } else { // 32 bpp
            if (use_masks) {
                // Extract using masks (assume little-endian pixels)
                uint32_t rmask = masks[0], gmask = masks[1], bmask = masks[2];
                int rshift = 0, gshift = 0, bshift = 0;
                while (((rmask >> rshift) & 1u) == 0 && rshift < 32) rshift++;
                while (((gmask >> gshift) & 1u) == 0 && gshift < 32) gshift++;
                while (((bmask >> bshift) & 1u) == 0 && bshift < 32) bshift++;
                int rbits = 32 - clz(rmask) - rshift;
                int gbits = 32 - clz(gmask) - gshift;
                int bbits = 32 - clz(bmask) - bshift;

                const uint32_t *src = (const uint32_t*)row;
                for (uint32_t x = 0; x < w; ++x) {
                    uint32_t px = src[x];
                    uint32_t R = (px & rmask) >> rshift;
                    uint32_t G = (px & gmask) >> gshift;
                    uint32_t B = (px & bmask) >> bshift;
                    // Normalize to 8-bit
                    if (rbits < 8) R = (R << (8 - rbits)) | (R >> (2*rbits - 8 > 0 ? 2*rbits - 8 : 0));
                    if (gbits < 8) G = (G << (8 - gbits)) | (G >> (2*gbits - 8 > 0 ? 2*gbits - 8 : 0));
                    if (bbits < 8) B = (B << (8 - bbits)) | (B >> (2*bbits - 8 > 0 ? 2*bbits - 8 : 0));
                    *dst++ = (uint8_t)R;
                    *dst++ = (uint8_t)G;
                    *dst++ = (uint8_t)B;
                    *dst++ = 255;
                }
            } else {
                // Assume BGRA (or BGRX) order in file (most common)
                const uint8_t *src = row;
                for (uint32_t x = 0; x < w; ++x) {
                    uint8_t B = src[0], G = src[1], R = src[2], A = src[3];
                    src += 4;
                    *dst++ = R;
                    *dst++ = G;
                    *dst++ = B;
                    *dst++ = (A == 0 ? 255 : A); // treat 0 alpha as opaque if it's just BGRX
                }
            }
        }
    }

    free(row);
    fclose(f);

    out_img->width = w;
    out_img->height = h;
    out_img->pixels = pixels;
    return true;
}

void free_image(ImageRGBA8 *img) {
    if (img && img->pixels) {
        free(img->pixels);
        img->pixels = NULL;
        img->width = img->height = 0;
    }
}

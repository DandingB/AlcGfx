#include "dds.h"

// Helpers to read little-endian binary safely
static bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    std::streamsize size = f.tellg();
    if (size < 0) return false;
    f.seekg(0, std::ios::beg);
    out.resize((size_t)size);
    if (!f.read(reinterpret_cast<char*>(out.data()), size)) return false;
    return true;
}

static uint32_t u32_at(const std::vector<uint8_t>& buf, size_t offset) {
    uint32_t v;
    std::memcpy(&v, buf.data() + offset, sizeof(uint32_t));
    return v;
}

// Map DDS/DXGI formats to our Format enum. Extend if you need more.
static DDSImage::Format FourCCToFormat(uint32_t fourcc) {
    using namespace detail;
    switch (fourcc) {
    case 0x31545844: /* "DXT1" */ return DDSImage::Format::BC1;
    case 0x33545844: /* "DXT3" */ return DDSImage::Format::BC2;
    case 0x35545844: /* "DXT5" */ return DDSImage::Format::BC3;
        // BC4/BC5 often encoded via 'ATI1' / 'ATI2' or direct DX10 formats - handle in DX10
    case 0x31315844: /* "DX10" */ return DDSImage::Format::UNKNOWN;
    default: return DDSImage::Format::UNKNOWN;
    }
}

static DDSImage::Format DxgiToFormat(uint32_t dxgi) {
    // Common DXGI formats used in DDS files for BCn & RGBA8
    // See DXGI_FORMAT enum values. We map the ones we expect.
    switch (dxgi) {
    case 71:  /* DXGI_FORMAT_BC1_UNORM */ return DDSImage::Format::BC1;
    case 74:  /* DXGI_FORMAT_BC2_UNORM */ return DDSImage::Format::BC2;
    case 77:  /* DXGI_FORMAT_BC3_UNORM */ return DDSImage::Format::BC3;
    case 80:  /* DXGI_FORMAT_BC4_UNORM */ return DDSImage::Format::BC4;
    case 83:  /* DXGI_FORMAT_BC5_UNORM */ return DDSImage::Format::BC5;
    case 28:  /* DXGI_FORMAT_R8G8B8A8_UNORM */ return DDSImage::Format::RGBA8_UNORM;
    case 61:  /* DXGI_FORMAT_R8G8B8A8_UNORM_SRGB */ return DDSImage::Format::RGBA8_UNORM;
    default: return DDSImage::Format::UNKNOWN;
    }
}

// Compute block-compressed level size (in bytes)
static size_t CalcBCSize(DDSImage::Format fmt, uint32_t width, uint32_t height) {
    if (fmt == DDSImage::Format::BC1 || fmt == DDSImage::Format::BC4) {
        uint32_t bw = std::max(1u, (width + 3) / 4);
        uint32_t bh = std::max(1u, (height + 3) / 4);
        return size_t(bw) * size_t(bh) * 8; // 8 bytes per block
    }
    else { // BC2, BC3, BC5 = 16 bytes per block
        uint32_t bw = std::max(1u, (width + 3) / 4);
        uint32_t bh = std::max(1u, (height + 3) / 4);
        return size_t(bw) * size_t(bh) * 16;
    }
}

static size_t CalcUncompressedMipSize(uint32_t width, uint32_t height, uint32_t bpp) {
    // bytes per row = width * (bpp/8). Return total bytes for whole image.
    return size_t(width) * size_t(height) * (bpp / 8);
}

// Main loader
bool LoadDDS(const std::string& path, DDSImage& out, std::string* outError) {
    std::vector<uint8_t> file;
    if (!readFile(path, file)) {
        if (outError) *outError = "Failed to open file";
        return false;
    }

    size_t off = 0;
    if (file.size() < 4) { if (outError) *outError = "File too small"; return false; }
    uint32_t magic = u32_at(file, off); off += 4;
    if (magic != detail::DDS_MAGIC) { if (outError) *outError = "Not a DDS file (magic mismatch)"; return false; }

    if (file.size() < off + sizeof(detail::DDSHeader)) { if (outError) *outError = "Incomplete DDS header"; return false; }
    detail::DDSHeader header;
    std::memcpy(&header, file.data() + off, sizeof(detail::DDSHeader));
    off += sizeof(detail::DDSHeader);

    // sanity checks
    if (header.dwSize != 124 || header.ddspf.dwSize != 32) {
        if (outError) *outError = "Invalid header sizes";
        return false;
    }

    out.width = header.dwWidth;
    out.height = header.dwHeight;
    out.depth = header.dwDepth ? header.dwDepth : 1;
    out.mipCount = header.dwMipMapCount ? header.dwMipMapCount : 1;
    out.arraySize = 1;
    out.isCubemap = (header.dwCaps2 & 0x00000200) != 0 || // DDSCAPS2_CUBEMAP
        (header.dwCaps2 & 0x0000FE00) != 0;   // any cubemap face flags

    // Determine format
    out.format = DDSImage::Format::UNKNOWN;
    bool hasDX10 = false;
    if (header.ddspf.dwFlags & detail::DDPF_FOURCC) {
        uint32_t fourcc = header.ddspf.dwFourCC;
        if (fourcc == 0x30315844) { // 'DX10' (note little-endian)
            hasDX10 = true;
        }
        else {
            out.format = FourCCToFormat(fourcc);
        }
    }
    else if ((header.ddspf.dwFlags & detail::DDPF_RGB) && header.ddspf.dwRGBBitCount == 32) {
        // Common 32-bit uncompressed RGBA (must detect masks)
        // Many DDS with 32-bit RGBA use masks 0x00FF0000/0x0000FF00/0x000000FF/0xFF000000 or similar.
        // We'll accept that as RGBA8.
        out.format = DDSImage::Format::RGBA8_UNORM;
    }

    detail::DDSHeaderDXT10 dx10 = {};
    if (hasDX10) {
        if (file.size() < off + sizeof(detail::DDSHeaderDXT10)) { if (outError) *outError = "Missing DX10 header"; return false; }
        std::memcpy(&dx10, file.data() + off, sizeof(detail::DDSHeaderDXT10));
        off += sizeof(detail::DDSHeaderDXT10);
        out.arraySize = dx10.arraySize ? dx10.arraySize : 1;
        out.isCubemap = (dx10.miscFlag & 0x4) != 0; // RESOURCE_MISC_TEXTURECUBE
        // Map DXGI format:
        out.format = DxgiToFormat(dx10.dxgiFormat);
        if (out.format == DDSImage::Format::UNKNOWN) {
            if (outError) *outError = "Unsupported DXGI dxgiFormat in DX10 header";
            return false;
        }
    }

    // Prepare to read image data
    out.mipOffsets.clear();
    out.data.clear();
    out.data.reserve(file.size() - off);

    // For cubemaps/arrays we have arraySize slices. Mip ordering: for arrayIndex in [0..arraySize-1] for mipLevel in [0..mipCount-1]
    // We'll store offsets in that same order: offsetIndex = arrayIndex * mipCount + mipLevel
    uint32_t arraySize = out.arraySize;
    uint32_t mipCount = out.mipCount;
    out.mipOffsets.resize(size_t(arraySize) * size_t(mipCount), SIZE_MAX);

    // iterate through slices and mip levels reading bytes
    size_t writePos = 0;
    for (uint32_t arrayIndex = 0; arrayIndex < arraySize; ++arrayIndex) {
        uint32_t w = out.width;
        uint32_t h = out.height;
        for (uint32_t mip = 0; mip < mipCount; ++mip) {
            size_t levelSize = 0;
            if (out.format == DDSImage::Format::RGBA8_UNORM) {
                // 4 bytes/pixel
                levelSize = CalcUncompressedMipSize(w, h, 32);
            }
            else if (out.format == DDSImage::Format::BC1 ||
                out.format == DDSImage::Format::BC2 ||
                out.format == DDSImage::Format::BC3 ||
                out.format == DDSImage::Format::BC4 ||
                out.format == DDSImage::Format::BC5) {
                levelSize = CalcBCSize(out.format, w, h);
            }
            else {
                if (outError) *outError = "Unsupported or unknown pixel format";
                return false;
            }

            if (off + levelSize > file.size()) { if (outError) *outError = "Unexpected EOF while reading image data"; return false; }

            // record offset
            size_t idx = size_t(arrayIndex) * size_t(mipCount) + size_t(mip);
            out.mipOffsets[idx] = writePos;

            // append bytes
            out.data.insert(out.data.end(), file.begin() + off, file.begin() + off + levelSize);
            writePos += levelSize;
            off += levelSize;

            // next mip dimensions
            if (w > 1) w >>= 1;
            if (h > 1) h >>= 1;
        }
    }

    // success
    return true;
}
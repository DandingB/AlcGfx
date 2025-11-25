#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <cstring>
#include <optional>

struct DDSImage {
    enum class Format {
        UNKNOWN,
        RGBA8_UNORM,   // 32-bit RGBA
        BC1,           // DXT1
        BC2,           // DXT3
        BC3,           // DXT5
        BC4,           // BC4/ATI1
        BC5            // BC5/ATI2
    };

    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t depth = 1;         // volume textures (usually 1)
    uint32_t mipCount = 1;
    uint32_t arraySize = 1;     // cubemap faces => 6
    bool isCubemap = false;
    Format format = Format::UNKNOWN;

    // Raw data is stored as contiguous bytes. We also provide mipOffsets so caller can
    // find each mip-level's data inside `data`. For array/cubemap textures the mip levels
    // are laid out with slices for each array index (common DDS ordering).
    std::vector<uint8_t> data;
    std::vector<size_t> mipOffsets; // size = mipCount * arraySize ; offsets indexing: mip + arrayIndex * mipCount
};

// Internal constants and structs (from MSDN DDS docs)
namespace detail {
    constexpr uint32_t DDS_MAGIC = 0x20534444; // "DDS "
    struct DDSPixelFormat {
        uint32_t dwSize;
        uint32_t dwFlags;
        uint32_t dwFourCC;
        uint32_t dwRGBBitCount;
        uint32_t dwRBitMask;
        uint32_t dwGBitMask;
        uint32_t dwBBitMask;
        uint32_t dwABitMask;
    };

    struct DDSHeader {
        uint32_t dwSize;
        uint32_t dwFlags;
        uint32_t dwHeight;
        uint32_t dwWidth;
        uint32_t dwPitchOrLinearSize;
        uint32_t dwDepth;
        uint32_t dwMipMapCount;
        uint32_t dwReserved1[11];
        DDSPixelFormat ddspf;
        uint32_t dwCaps;
        uint32_t dwCaps2;
        uint32_t dwCaps3;
        uint32_t dwCaps4;
        uint32_t dwReserved2;
    };

    // DX10 header (if fourCC == 'DX10')
    struct DDSHeaderDXT10 {
        uint32_t dxgiFormat;
        uint32_t resourceDimension;
        uint32_t miscFlag;
        uint32_t arraySize;
        uint32_t miscFlags2;
    };

    // DDS pixel flags
    constexpr uint32_t DDPF_FOURCC = 0x4;
    constexpr uint32_t DDPF_RGB = 0x40;
    constexpr uint32_t DDPF_ALPHAPIXELS = 0x1;
}


bool LoadDDS(const std::string& path, DDSImage& out, std::string* outError = nullptr);
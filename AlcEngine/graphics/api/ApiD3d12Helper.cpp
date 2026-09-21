#define NOMINMAX
#include "ApiD3d12Helper.h"

template <typename T>
inline T AlignUpWithMask(T value, size_t mask)
{
    return (T)(((size_t)value + mask) & ~mask);
}

template <typename T>
inline T AlignDownWithMask(T value, size_t mask)
{
    return (T)((size_t)value & ~mask);
}

template <typename T>
inline T AlignUp(T value, size_t alignment)
{
    return AlignUpWithMask(value, alignment - 1);
}

template <typename T>
inline T AlignDown(T value, size_t alignment)
{
    return AlignDownWithMask(value, alignment - 1);
}

template <typename T>
inline bool IsAligned(T value, size_t alignment)
{
    return 0 == ((size_t)value & (alignment - 1));
}

template <typename T>
inline T DivideByMultiple(T value, size_t alignment)
{
    return (T)((value + alignment - 1) / alignment);
}


AlcPixelFormat ToAlcPixelFormat(DXGI_FORMAT format)
{
    switch (format)
    {
    case DXGI_FORMAT_UNKNOWN:               return AlcPixelFormat::Unknown;
    case DXGI_FORMAT_R32G32B32A32_FLOAT:    return AlcPixelFormat::R32G32B32A32_Float;
    case DXGI_FORMAT_R16G16B16A16_FLOAT:    return AlcPixelFormat::R16G16B16A16_Float;
    }
    return AlcPixelFormat::Unknown;
}


IDXGIAdapter1* GetAdapter(IDXGIFactory4* dxgiFactory)
{
    HRESULT hr;
    IDXGIAdapter1* adapter; // adapters are the graphics card (this includes the embedded graphics on the motherboard)

    int adapterIndex = 0; // we'll start looking for directx 12  compatible graphics devices starting at index 0

    bool adapterFound = false; // set this to true when a good one was found

    // find first hardware gpu that supports d3d 12
    while (dxgiFactory->EnumAdapters1(adapterIndex, &adapter) != DXGI_ERROR_NOT_FOUND)
    {
        DXGI_ADAPTER_DESC1 desc;
        adapter->GetDesc1(&desc);

        if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
        {
            // we dont want a software device
            continue;
        }

        // we want a device that is compatible with direct3d 12 (feature level 11 or higher)
        hr = D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, _uuidof(ID3D12Device), nullptr);
        if (SUCCEEDED(hr))
        {
            adapterFound = true;
            break;
        }

        adapterIndex++;
    }

    if (!adapterFound)
    {
        return nullptr;
    }

    return adapter;
}

void ConvertPixelFormat(
    AlcPixelFormat fmt,
    DXGI_FORMAT& outResourceFormat,
    DXGI_FORMAT& outSrvFormat,
    DXGI_FORMAT& outRtvFormat,
    DXGI_FORMAT& outDsvFormat,
    DXGI_FORMAT& outUavFormat)
{
    switch (fmt)
    {
    case AlcPixelFormat::R32G32B32A32_Float:
        outResourceFormat = DXGI_FORMAT_R32G32B32A32_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R32G32B32A32_FLOAT;
        outRtvFormat = DXGI_FORMAT_R32G32B32A32_FLOAT;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_R32G32B32A32_FLOAT;
        break;
    case AlcPixelFormat::R16G16B16A16_Float:
        outResourceFormat = DXGI_FORMAT_R16G16B16A16_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
        outRtvFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
        break;

    case AlcPixelFormat::R10G10B10A2_UNORM:
        outResourceFormat = DXGI_FORMAT_R10G10B10A2_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
        outRtvFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
        outDsvFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
        outUavFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
        break;

    case AlcPixelFormat::R8G8B8A8_UNORM:
        outResourceFormat = DXGI_FORMAT_R8G8B8A8_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        outRtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        break;

    case AlcPixelFormat::R8G8B8A8_UNORM_SRGB:
        // Typeless resource so we can use sRGB for sampling and UNORM for UAV.
        outResourceFormat = DXGI_FORMAT_R8G8B8A8_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        outRtvFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_R8G8B8A8_UNORM; // UAVs can't be sRGB.
        break;

    case AlcPixelFormat::D32_Float:
        outResourceFormat = DXGI_FORMAT_R32_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R32_FLOAT;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_D32_FLOAT;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC1_UNORM:
        outResourceFormat = DXGI_FORMAT_BC1_UNORM;
        outSrvFormat = DXGI_FORMAT_BC1_UNORM;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC1_UNORM_SRGB:
        outResourceFormat = DXGI_FORMAT_BC1_UNORM_SRGB;
        outSrvFormat = DXGI_FORMAT_BC1_UNORM_SRGB;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;


    case AlcPixelFormat::BC2_UNORM:
        outResourceFormat = DXGI_FORMAT_BC2_UNORM;
        outSrvFormat = DXGI_FORMAT_BC2_UNORM;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC2_UNORM_SRGB:
        outResourceFormat = DXGI_FORMAT_BC2_UNORM_SRGB;
        outSrvFormat = DXGI_FORMAT_BC2_UNORM_SRGB;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC3_UNORM:
        outResourceFormat = DXGI_FORMAT_BC3_UNORM;
        outSrvFormat = DXGI_FORMAT_BC3_UNORM;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC3_UNORM_SRGB:
        outResourceFormat = DXGI_FORMAT_BC3_UNORM_SRGB;
        outSrvFormat = DXGI_FORMAT_BC3_UNORM_SRGB;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    default:
        outResourceFormat = DXGI_FORMAT_UNKNOWN;
        outSrvFormat = DXGI_FORMAT_UNKNOWN;
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;
    }
}

D3D12_HEAP_TYPE ConvertHeapType(AlcCpuAccess access)
{
    switch (access)
    {
    case AlcCpuAccess::Private: return D3D12_HEAP_TYPE_DEFAULT;
    case AlcCpuAccess::Shared:  return D3D12_HEAP_TYPE_UPLOAD; // simple model: CPU-updated textures
    default:      return D3D12_HEAP_TYPE_DEFAULT;
    }
}


D3D12_RESOURCE_FLAGS CalcResourceFlags(const AlcTextureDesc& inDesc)
{
    const uint32_t usage = static_cast<uint32_t>(inDesc.usage);
    const bool shaderWrite = (usage & ShaderWrite) != 0;
    const bool renderTarget = (usage & RenderTarget) != 0;
    const bool depthStencil = (usage & DepthStencil) != 0;

    D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE;

    if (depthStencil)
    {
        flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        // We intentionally do NOT set DENY_SHADER_RESOURCE, so we can optionally create an SRV.
    }
    else
    {
        if (renderTarget)
            flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        if (shaderWrite)
            flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }

    return flags;
}


D3D12_RESOURCE_STATES CalcInitialState(
    const AlcTextureDesc& inDesc,
    bool hasUav,
    bool hasRtv,
    bool hasDsv,
    D3D12_HEAP_TYPE heapType)
{
    // For UPLOAD heap, resources must remain GENERIC_READ.
    if (heapType == D3D12_HEAP_TYPE_UPLOAD)
        return D3D12_RESOURCE_STATE_GENERIC_READ;

    const uint32_t usage = static_cast<uint32_t>(inDesc.usage);
    const bool shaderRead = (usage & ShaderRead) != 0;
    const bool depthStencil = (usage & DepthStencil) != 0;

    if (hasDsv && depthStencil)
        return D3D12_RESOURCE_STATE_DEPTH_WRITE;

    if (hasRtv)
        return D3D12_RESOURCE_STATE_RENDER_TARGET;

    if (hasUav)
        return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;

    if (shaderRead)
        return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE |
        D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;

    return D3D12_RESOURCE_STATE_COMMON;
}

void FillSrvDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_SHADER_RESOURCE_VIEW_DESC& srvDesc)
{
    switch (viewDesc.viewType)
    {
    case AlcTextureViewDesc::TextureViewType1D:
        if (texDesc.arraySize <= 1)
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1D;
            srvDesc.Texture1D.MostDetailedMip = viewDesc.baseMipLevel;
            srvDesc.Texture1D.MipLevels = viewDesc.mipCount;
            srvDesc.Texture1D.ResourceMinLODClamp = 0.0f;
        }
        else
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1DARRAY;
            srvDesc.Texture1DArray.MostDetailedMip = viewDesc.baseMipLevel;
            srvDesc.Texture1DArray.MipLevels = viewDesc.mipCount;
            srvDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            srvDesc.Texture1DArray.ArraySize = 1;
            srvDesc.Texture1DArray.ResourceMinLODClamp = 0.0f;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2D:
        if (texDesc.arraySize <= 1)
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
            srvDesc.Texture2D.MostDetailedMip = viewDesc.baseMipLevel;
            srvDesc.Texture2D.MipLevels = viewDesc.mipCount;
            srvDesc.Texture2D.PlaneSlice = 0;
            srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;
        }
        else
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
            srvDesc.Texture2DArray.MostDetailedMip = viewDesc.baseMipLevel;
            srvDesc.Texture2DArray.MipLevels = viewDesc.mipCount;
            srvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            srvDesc.Texture2DArray.ArraySize = 1;
            srvDesc.Texture2DArray.PlaneSlice = 0;
            srvDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2DMultisample:
        if (texDesc.arraySize <= 1)
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
        }
        else
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY;
            srvDesc.Texture2DMSArray.FirstArraySlice = viewDesc.baseArrayLayer;
            srvDesc.Texture2DMSArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewTypeCube:
		assert(texDesc.arraySize % 6 == 0);
        if (texDesc.arraySize == 6)
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
            srvDesc.TextureCube.MostDetailedMip = viewDesc.baseMipLevel;
            srvDesc.TextureCube.MipLevels = viewDesc.mipCount;
            srvDesc.TextureCube.ResourceMinLODClamp = 0.0f;
        }
        else
        {
            srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
            srvDesc.TextureCubeArray.MostDetailedMip = viewDesc.baseMipLevel;
            srvDesc.TextureCubeArray.MipLevels = viewDesc.mipCount;
            srvDesc.TextureCubeArray.First2DArrayFace = viewDesc.baseArrayLayer;
            srvDesc.TextureCubeArray.NumCubes = 1;
            srvDesc.TextureCubeArray.ResourceMinLODClamp = 0.0f;
        }
        break;

    case AlcTextureViewDesc::TextureViewType3D:
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
        srvDesc.Texture3D.MostDetailedMip = viewDesc.baseMipLevel;
        srvDesc.Texture3D.MipLevels = viewDesc.mipCount;
        srvDesc.Texture3D.ResourceMinLODClamp = 0.0f;
        break;

    case AlcTextureViewDesc::TextureViewType1DArray:
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1DARRAY;
        srvDesc.Texture1DArray.MostDetailedMip = viewDesc.baseMipLevel;
        srvDesc.Texture1DArray.MipLevels = viewDesc.mipCount;
        srvDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        srvDesc.Texture1DArray.ArraySize = viewDesc.arraySize;
        srvDesc.Texture1DArray.ResourceMinLODClamp = 0.0f;
        break;
    case AlcTextureViewDesc::TextureViewType2DArray:
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
        srvDesc.Texture2DArray.MostDetailedMip = viewDesc.baseMipLevel;
        srvDesc.Texture2DArray.MipLevels = viewDesc.mipCount;
        srvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        srvDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        srvDesc.Texture2DArray.PlaneSlice = 0;
        srvDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;
        break;
    case AlcTextureViewDesc::TextureViewType2DMultisampleArray:
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY;
        srvDesc.Texture2DMSArray.FirstArraySlice = viewDesc.baseArrayLayer;
        srvDesc.Texture2DMSArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewTypeCubeArray:
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
        srvDesc.TextureCubeArray.MostDetailedMip = viewDesc.baseMipLevel;
        srvDesc.TextureCubeArray.MipLevels = viewDesc.mipCount;
        srvDesc.TextureCubeArray.First2DArrayFace = viewDesc.baseArrayLayer;
        srvDesc.TextureCubeArray.NumCubes = viewDesc.arraySize / 6;
        srvDesc.TextureCubeArray.ResourceMinLODClamp = 0.0f;
        break;
    }
}

void FillUavDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_UNORDERED_ACCESS_VIEW_DESC& uavDesc)
{
    switch (viewDesc.viewType)
    {
    case AlcTextureViewDesc::TextureViewType1D:
        if (texDesc.arraySize <= 1)
        {
            uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE1D;
            uavDesc.Texture1D.MipSlice = viewDesc.baseMipLevel;
        }
        else
        {
            uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE1DARRAY;
            uavDesc.Texture1DArray.MipSlice = viewDesc.baseMipLevel;
            uavDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            uavDesc.Texture1DArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2D:
        if (texDesc.arraySize <= 1)
        {
            uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
            uavDesc.Texture2D.MipSlice = viewDesc.baseMipLevel;
            uavDesc.Texture2D.PlaneSlice = 0;
        }
        else
        {
            uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
            uavDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
            uavDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            uavDesc.Texture2DArray.ArraySize = 1;
            uavDesc.Texture2DArray.PlaneSlice = 0;
        }
        break;

    case AlcTextureViewDesc::TextureViewTypeCube:
        // RWTexture2DArray in HLSL, since RWTextureCube isn't a thing.
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
        uavDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        uavDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        uavDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        uavDesc.Texture2DArray.PlaneSlice = 0;
        break;

    case AlcTextureViewDesc::TextureViewType3D:
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE3D;
        uavDesc.Texture3D.MipSlice = viewDesc.baseMipLevel;
        uavDesc.Texture3D.FirstWSlice = viewDesc.baseArrayLayer;
        uavDesc.Texture3D.WSize = viewDesc.arraySize;
        break;

    case AlcTextureViewDesc::TextureViewType1DArray:
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE1DARRAY;
        uavDesc.Texture1DArray.MipSlice = viewDesc.baseMipLevel;
        uavDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        uavDesc.Texture1DArray.ArraySize = viewDesc.arraySize;
        break;

    case AlcTextureViewDesc::TextureViewType2DArray:
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
        uavDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        uavDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        uavDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        uavDesc.Texture2DArray.PlaneSlice = 0;
        break;

    case AlcTextureViewDesc::TextureViewTypeCubeArray:
        uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
        uavDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        uavDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        uavDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        uavDesc.Texture2DArray.PlaneSlice = 0;
        break;

    default:
        // No UAV for MSAA or unsupported types.
        break;
    }
}

void FillRtvDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_RENDER_TARGET_VIEW_DESC& rtvDesc)
{
    switch (viewDesc.viewType)
    {
    case AlcTextureViewDesc::TextureViewType1D:
        if (texDesc.arraySize <= 1)
        {
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1D;
            rtvDesc.Texture1D.MipSlice = viewDesc.baseMipLevel;
        }
        else
        {
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1DARRAY;
            rtvDesc.Texture1DArray.MipSlice = viewDesc.baseMipLevel;
            rtvDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            rtvDesc.Texture1DArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2D:
        if (texDesc.arraySize <= 1)
        {
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
            rtvDesc.Texture2D.MipSlice = viewDesc.baseMipLevel;
            rtvDesc.Texture2D.PlaneSlice = 0;
        }
        else
        {
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
            rtvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
            rtvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            rtvDesc.Texture2DArray.ArraySize = 1;
            rtvDesc.Texture2DArray.PlaneSlice = 0;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2DMultisample:
        if (texDesc.arraySize <= 1)
        {
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
        }
        else
        {
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
            rtvDesc.Texture2DMSArray.FirstArraySlice = viewDesc.baseArrayLayer;
            rtvDesc.Texture2DMSArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewTypeCube:
        // As 2D array(6 faces per cube).
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        rtvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        rtvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        rtvDesc.Texture2DArray.ArraySize = 6;
        rtvDesc.Texture2DArray.PlaneSlice = 0;
        break;

    case AlcTextureViewDesc::TextureViewType3D:
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE3D;
        rtvDesc.Texture3D.MipSlice = viewDesc.baseMipLevel;
        rtvDesc.Texture3D.FirstWSlice = viewDesc.baseArrayLayer;
        rtvDesc.Texture3D.WSize = viewDesc.arraySize;
        break;

    case AlcTextureViewDesc::TextureViewType1DArray:
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1DARRAY;
        rtvDesc.Texture1DArray.MipSlice = viewDesc.baseMipLevel;
        rtvDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        rtvDesc.Texture1DArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewType2DArray:
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        rtvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        rtvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        rtvDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewType2DMultisampleArray:
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
        rtvDesc.Texture2DMSArray.FirstArraySlice = viewDesc.baseArrayLayer;
        rtvDesc.Texture2DMSArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewTypeCubeArray:
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
        rtvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        rtvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        rtvDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        rtvDesc.Texture2DArray.PlaneSlice = 0;
        break;
    }
}

void FillDsvDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_DEPTH_STENCIL_VIEW_DESC& dsvDesc)
{
    switch (viewDesc.viewType)
    {
    case AlcTextureViewDesc::TextureViewType1D:
        if (texDesc.arraySize <= 1)
        {
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE1D;
            dsvDesc.Texture1D.MipSlice = viewDesc.baseMipLevel;
        }
        else
        {
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE1DARRAY;
            dsvDesc.Texture1DArray.MipSlice = viewDesc.baseMipLevel;
            dsvDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            dsvDesc.Texture1DArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2D:
        if (texDesc.arraySize <= 1)
        {
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
            dsvDesc.Texture2D.MipSlice = viewDesc.baseMipLevel;
        }
        else
        {
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
            dsvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
            dsvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
            dsvDesc.Texture2DArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewType2DMultisample:
        if (texDesc.arraySize <= 1)
        {
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
        }
        else
        {
            dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMSARRAY;
            dsvDesc.Texture2DMSArray.FirstArraySlice = viewDesc.baseArrayLayer;
            dsvDesc.Texture2DMSArray.ArraySize = 1;
        }
        break;

    case AlcTextureViewDesc::TextureViewTypeCube:
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
        dsvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        dsvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        dsvDesc.Texture2DArray.ArraySize = 6;
        break;

    case AlcTextureViewDesc::TextureViewType1DArray:
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE1DARRAY;
        dsvDesc.Texture1DArray.MipSlice = viewDesc.baseMipLevel;
        dsvDesc.Texture1DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        dsvDesc.Texture1DArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewType2DArray:
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
        dsvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        dsvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        dsvDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewType2DMultisampleArray:
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMSARRAY;
        dsvDesc.Texture2DMSArray.FirstArraySlice = viewDesc.baseArrayLayer;
        dsvDesc.Texture2DMSArray.ArraySize = viewDesc.arraySize;
        break;
    case AlcTextureViewDesc::TextureViewTypeCubeArray:
        dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
        dsvDesc.Texture2DArray.MipSlice = viewDesc.baseMipLevel;
        dsvDesc.Texture2DArray.FirstArraySlice = viewDesc.baseArrayLayer;
        dsvDesc.Texture2DArray.ArraySize = viewDesc.arraySize;
        break;
    }
}


D3D12_SHADER_VISIBILITY MapVisibility(AlcShaderStage stages)
{
    const uint32_t s = static_cast<uint32_t>(stages);

    if (s & static_cast<uint32_t>(AlcShaderStage::Compute))
        return D3D12_SHADER_VISIBILITY_ALL;

    int bitcount = 0;
    if (s & static_cast<uint32_t>(AlcShaderStage::Vertex)) ++bitcount;
    if (s & static_cast<uint32_t>(AlcShaderStage::Pixel)) ++bitcount;
    if (s & static_cast<uint32_t>(AlcShaderStage::Domain)) ++bitcount;
    if (s & static_cast<uint32_t>(AlcShaderStage::Hull)) ++bitcount;

    if (bitcount != 1)
        return D3D12_SHADER_VISIBILITY_ALL;

    if (s & static_cast<uint32_t>(AlcShaderStage::Vertex)) return D3D12_SHADER_VISIBILITY_VERTEX;
    if (s & static_cast<uint32_t>(AlcShaderStage::Pixel))  return D3D12_SHADER_VISIBILITY_PIXEL;
    if (s & static_cast<uint32_t>(AlcShaderStage::Domain)) return D3D12_SHADER_VISIBILITY_DOMAIN;
    if (s & static_cast<uint32_t>(AlcShaderStage::Hull))   return D3D12_SHADER_VISIBILITY_HULL;

    return D3D12_SHADER_VISIBILITY_ALL;
}


void ToD3d12RootSignature(const AlcBindingLayout& bindingLayout, std::vector<D3D12_ROOT_PARAMETER>& outRootParameters, std::vector<D3D12_DESCRIPTOR_RANGE>& outRanges,
    D3d12RootParameterMappings& outParameterMappings, D3d12BindingLayoutMappings& outBindingLayoutMappings)
{

    // Root parameters (ordered exactly as they will be put into the root signature)
    outRootParameters.reserve(bindingLayout.size());
    outRanges.reserve(bindingLayout.size());
    outParameterMappings.clear();

    //      Visibility,                        
    std::map<uint32_t, std::pair<std::vector<D3D12_DESCRIPTOR_RANGE>, std::vector<uint32_t>>> rangesByVisibility;

    for (uint32_t bindingIndex = 0; bindingIndex < static_cast<uint32_t>(bindingLayout.size()); ++bindingIndex)
    {
        const AlcBindingDesc& b = bindingLayout[bindingIndex];

        // CBV: read-only Buffer => top-level CBV root parameter
        if (b.type == AlcBindingType::Buffer)
        {
            D3D12_ROOT_PARAMETER rp = {};
            switch (b.usage)
            {
            case AlcBindingUsage::Uniform: rp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV; break;
            case AlcBindingUsage::ShaderRead: rp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV; break;
            case AlcBindingUsage::ShaderWrite: rp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV; break;
            }
            rp.Descriptor.RegisterSpace = 0;
            rp.Descriptor.ShaderRegister = b.shaderRegister;
            rp.ShaderVisibility = MapVisibility(b.stages);

            outRootParameters.push_back(rp);

            // mapping: this root parameter corresponds to single slot (bindingIndex)
            D3d12RootParameterMapping mapping = {};
            mapping.isDescriptorTable = false;
            mapping.slotIndex = bindingIndex;
            outParameterMappings.push_back(std::move(mapping));
        }
        else
        {   
            // Descriptor range (SRV / UAV / SAMPLER)
            D3D12_DESCRIPTOR_RANGE range = {};
            range.NumDescriptors = 1;
            range.BaseShaderRegister = b.shaderRegister;
            range.RegisterSpace = 0;
            range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

            if (b.type == AlcBindingType::Texture)
            {
                if (b.usage == AlcBindingUsage::ShaderRead)
                    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
                else
                    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
            }
            else if (b.type == AlcBindingType::Sampler)
            {
                range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
            }

            const D3D12_SHADER_VISIBILITY vis = MapVisibility(b.stages);
            rangesByVisibility[static_cast<uint32_t>(vis)].first.push_back(range);
            rangesByVisibility[static_cast<uint32_t>(vis)].second.push_back(bindingIndex);
        }
    }

    for (const auto& kv : rangesByVisibility)
    {
        const uint32_t visKey = kv.first;
        const std::vector<D3D12_DESCRIPTOR_RANGE>& groupRanges = kv.second.first;
        const std::vector<uint32_t>& groupIndices = kv.second.second;
        assert(groupRanges.size() == groupIndices.size());
        if (groupRanges.empty()) continue;

        // Record offset in allRanges so we can set pDescriptorRanges to &allRanges[offset]
        size_t offset = outRanges.size();
        outRanges.insert(outRanges.end(), groupRanges.begin(), groupRanges.end());

        // Create root parameter descriptor table
        D3D12_ROOT_PARAMETER rp = {};
        rp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        rp.DescriptorTable.NumDescriptorRanges = static_cast<UINT>(groupRanges.size());
        // pointer will be set after allRanges is finalized - but it's valid now because we'll not modify allRanges further
        rp.DescriptorTable.pDescriptorRanges = &outRanges[offset];
        rp.ShaderVisibility = static_cast<D3D12_SHADER_VISIBILITY>(visKey);

        outRootParameters.push_back(rp);

        // mapping: descriptor table corresponds to these binding indices (in same order)
        D3d12RootParameterMapping mapping = {};
        mapping.isDescriptorTable = true;
        mapping.descriptorTable = groupIndices; // copy indices
        mapping.slotIndex = UINT32_MAX;
        outParameterMappings.push_back(std::move(mapping));
    }

    outBindingLayoutMappings.resize(bindingLayout.size());

    for (int i = 0; i < outBindingLayoutMappings.size(); i++)
    {
        for (int m = 0; m < outParameterMappings.size(); m++)
        {                                   
            if (!outParameterMappings[m].isDescriptorTable)
            {
                if (outParameterMappings[m].slotIndex == i)
                {
                    outBindingLayoutMappings[i] = m;
                    break;
                }
            }
            else
            {
                for (int t = 0; t < outParameterMappings[m].descriptorTable.size(); t++)
                {
                    if (outParameterMappings[m].descriptorTable[t] == i)
                    {
                        outBindingLayoutMappings[i] = m;
                        break;
                    }
                }
            }
        }
    }
}



D3D12_FILTER ToD3D12Filter(
    AlcSampler::Filter minFilter,
    AlcSampler::Filter magFilter,
    AlcSampler::Filter mipFilter,
    bool comparison = false)
{
    const bool minLinear = (minFilter == AlcSampler::Linear);
    const bool magLinear = (magFilter == AlcSampler::Linear);
    const bool mipLinear = (mipFilter == AlcSampler::Linear);

    if (!comparison)
    {
        if (!minLinear && !magLinear && !mipLinear) return D3D12_FILTER_MIN_MAG_MIP_POINT;
        if (!minLinear && !magLinear && mipLinear) return D3D12_FILTER_MIN_MAG_POINT_MIP_LINEAR;
        if (!minLinear && magLinear && !mipLinear) return D3D12_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT;
        if (!minLinear && magLinear && mipLinear) return D3D12_FILTER_MIN_POINT_MAG_MIP_LINEAR;
        if (minLinear && !magLinear && !mipLinear) return D3D12_FILTER_MIN_LINEAR_MAG_MIP_POINT;
        if (minLinear && !magLinear && mipLinear) return D3D12_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR;
        if (minLinear && magLinear && !mipLinear) return D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    }
    else
    {
        if (!minLinear && !magLinear && !mipLinear) return D3D12_FILTER_COMPARISON_MIN_MAG_MIP_POINT;
        if (!minLinear && !magLinear && mipLinear) return D3D12_FILTER_COMPARISON_MIN_MAG_POINT_MIP_LINEAR;
        if (!minLinear && magLinear && !mipLinear) return D3D12_FILTER_COMPARISON_MIN_POINT_MAG_LINEAR_MIP_POINT;
        if (!minLinear && magLinear && mipLinear) return D3D12_FILTER_COMPARISON_MIN_POINT_MAG_MIP_LINEAR;
        if (minLinear && !magLinear && !mipLinear) return D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_MIP_POINT;
        if (minLinear && !magLinear && mipLinear) return D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_POINT_MIP_LINEAR;
        if (minLinear && magLinear && !mipLinear) return D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
        return D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
    }
}

D3D12_TEXTURE_ADDRESS_MODE ToD3D12AddressMode(AlcSampler::AddressMode mode)
{
    switch (mode)
    {
    case AlcSampler::Wrap: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    case AlcSampler::Mirror: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
    case AlcSampler::Clamp: return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    case AlcSampler::Border: return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
    case AlcSampler::MirrorOnce: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE;
    }
}

D3D12_COMPARISON_FUNC ToD3D12CompareFunction(AlcSampler::CompareFunc func)
{
    switch (func)
    {
    case AlcSampler::Never: return D3D12_COMPARISON_FUNC_NEVER;
    case AlcSampler::Less: return D3D12_COMPARISON_FUNC_LESS;
    case AlcSampler::Equal: return D3D12_COMPARISON_FUNC_EQUAL;
    case AlcSampler::LessEqual: return D3D12_COMPARISON_FUNC_LESS_EQUAL;
    case AlcSampler::Greater: return D3D12_COMPARISON_FUNC_GREATER;
    case AlcSampler::NotEqual: return D3D12_COMPARISON_FUNC_NOT_EQUAL;
    case AlcSampler::GreaterEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
    case AlcSampler::Always: return D3D12_COMPARISON_FUNC_ALWAYS;
    }
}

D3D12_STATIC_BORDER_COLOR ToD3D12BorderColor(AlcSampler::BorderColor borderColor)
{
    switch (borderColor)
    {
    case AlcSampler::TransparentBlack: return D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    case AlcSampler::OpaqueBlack: return D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK;
    case AlcSampler::OpaqueWhite: return D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE;
    }
}

void ToD3d12StaticSampler(const AlcSampler& samplerDesc, D3D12_STATIC_SAMPLER_DESC& d3d12SamplerDesc, uint32_t shaderRegister)
{
    bool compare = samplerDesc.compareFunction != AlcSampler::Never;

    if (samplerDesc.maxAnisotropy > 1) {
        d3d12SamplerDesc.Filter = D3D12_FILTER_ANISOTROPIC;
        d3d12SamplerDesc.MaxAnisotropy = samplerDesc.maxAnisotropy;
    }
    else {
        d3d12SamplerDesc.Filter = ToD3D12Filter(
            samplerDesc.minFilter,
            samplerDesc.magFilter,
            samplerDesc.mipFilter,
            compare
        );
        d3d12SamplerDesc.MaxAnisotropy = 1;
    }

    d3d12SamplerDesc.AddressU = ToD3D12AddressMode(samplerDesc.addressModeU);
    d3d12SamplerDesc.AddressV = ToD3D12AddressMode(samplerDesc.addressModeV);
    d3d12SamplerDesc.AddressW = ToD3D12AddressMode(samplerDesc.addressModeW);
    d3d12SamplerDesc.MipLODBias = samplerDesc.mipLODBias;
    d3d12SamplerDesc.ComparisonFunc = ToD3D12CompareFunction(samplerDesc.compareFunction);
    d3d12SamplerDesc.BorderColor = ToD3D12BorderColor(samplerDesc.borderColor);
    d3d12SamplerDesc.MinLOD = samplerDesc.minLOD;
    d3d12SamplerDesc.MaxLOD = samplerDesc.maxLOD;
    d3d12SamplerDesc.ShaderRegister = shaderRegister;
    d3d12SamplerDesc.RegisterSpace = 0;
    d3d12SamplerDesc.ShaderVisibility = MapVisibility(samplerDesc.stages);
}



DXDescriptorAllocation::DXDescriptorAllocation()
    : m_Descriptor{ 0 }
    , m_NumHandles(0)
    , m_DescriptorSize(0)
    , m_Page(nullptr)
{
}

DXDescriptorAllocation::DXDescriptorAllocation(D3D12_CPU_DESCRIPTOR_HANDLE descriptor, uint32_t numHandles, uint32_t descriptorSize, std::shared_ptr<DXDescriptorAllocatorPage> page)
    : m_Descriptor(descriptor)
    , m_NumHandles(numHandles)
    , m_DescriptorSize(descriptorSize)
    , m_Page(page)
{
}

DXDescriptorAllocation::~DXDescriptorAllocation()
{
    Free();
}

DXDescriptorAllocation::DXDescriptorAllocation(DXDescriptorAllocation&& allocation)
    : m_Descriptor(allocation.m_Descriptor)
    , m_NumHandles(allocation.m_NumHandles)
    , m_DescriptorSize(allocation.m_DescriptorSize)
    , m_Page(std::move(allocation.m_Page))
{
    allocation.m_Descriptor.ptr = 0;
    allocation.m_NumHandles = 0;
    allocation.m_DescriptorSize = 0;
}

DXDescriptorAllocation& DXDescriptorAllocation::operator=(DXDescriptorAllocation&& other)
{
    // Free this descriptor if it points to anything.
    Free();

    m_Descriptor = other.m_Descriptor;
    m_NumHandles = other.m_NumHandles;
    m_DescriptorSize = other.m_DescriptorSize;
    m_Page = std::move(other.m_Page);

    other.m_Descriptor.ptr = 0;
    other.m_NumHandles = 0;
    other.m_DescriptorSize = 0;

    return *this;
}

void DXDescriptorAllocation::Free()
{
    if (!IsNull() && m_Page)
    {
        m_Page->Free(std::move(*this), g_CurrentFrameNumber);

        m_Descriptor.ptr = 0;
        m_NumHandles = 0;
        m_DescriptorSize = 0;
        m_Page.reset();
    }
}

// Check if this a valid descriptor.
bool DXDescriptorAllocation::IsNull() const
{
    return m_Descriptor.ptr == 0;
}

// Get a descriptor at a particular offset in the allocation.
D3D12_CPU_DESCRIPTOR_HANDLE DXDescriptorAllocation::GetDescriptorHandle(uint32_t offset) const
{
    assert(offset < m_NumHandles);
    return { m_Descriptor.ptr + (m_DescriptorSize * offset) };
}

uint32_t DXDescriptorAllocation::GetNumHandles() const
{
    return m_NumHandles;
}

std::shared_ptr<DXDescriptorAllocatorPage> DXDescriptorAllocation::GetDescriptorAllocatorPage() const
{
    return m_Page;
}







DXDescriptorAllocator::DXDescriptorAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type, ID3D12Device* device, uint32_t numDescriptorsPerHeap)
    : m_HeapType(type)
	, m_DeviceRef(device)
    , m_NumDescriptorsPerHeap(numDescriptorsPerHeap)
{
}

DXDescriptorAllocator::~DXDescriptorAllocator()
{
}

std::shared_ptr<DXDescriptorAllocatorPage> DXDescriptorAllocator::CreateAllocatorPage()
{
    auto newPage = std::make_shared<DXDescriptorAllocatorPage>(m_HeapType, m_NumDescriptorsPerHeap, m_DeviceRef);

    m_HeapPool.emplace_back(newPage);
    m_AvailableHeaps.insert(m_HeapPool.size() - 1);

    return newPage;
}

DXDescriptorAllocation DXDescriptorAllocator::Allocate(uint32_t numDescriptors)
{
    std::lock_guard<std::mutex> lock(m_AllocationMutex);

    DXDescriptorAllocation allocation;

    for (auto iter = m_AvailableHeaps.begin(); iter != m_AvailableHeaps.end(); ++iter)
    {
        auto allocatorPage = m_HeapPool[*iter];

        allocation = allocatorPage->Allocate(numDescriptors);

        if (allocatorPage->NumFreeHandles() == 0)
        {
            iter = m_AvailableHeaps.erase(iter);
        }

        // A valid allocation has been found.
        if (!allocation.IsNull())
        {
            break;
        }
    }

    // No available heap could satisfy the requested number of descriptors.
    if (allocation.IsNull())
    {
        m_NumDescriptorsPerHeap = std::max(m_NumDescriptorsPerHeap, numDescriptors);
        auto newPage = CreateAllocatorPage();

        allocation = newPage->Allocate(numDescriptors);
    }

    return allocation;
}

void DXDescriptorAllocator::ReleaseStaleDescriptors(uint64_t frameNumber)
{
    std::lock_guard<std::mutex> lock(m_AllocationMutex);

    for (size_t i = 0; i < m_HeapPool.size(); ++i)
    {
        auto page = m_HeapPool[i];

        page->ReleaseStaleDescriptors(frameNumber);

        if (page->NumFreeHandles() > 0)
        {
            m_AvailableHeaps.insert(i);
        }
    }
}






DXDescriptorAllocatorPage::DXDescriptorAllocatorPage(D3D12_DESCRIPTOR_HEAP_TYPE type, uint32_t numDescriptors, ID3D12Device* device)
    : m_HeapType(type)
    , m_NumDescriptorsInHeap(numDescriptors)
{

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = m_HeapType;
    heapDesc.NumDescriptors = m_NumDescriptorsInHeap;

    device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_d3d12DescriptorHeap));

    m_BaseDescriptor = m_d3d12DescriptorHeap->GetCPUDescriptorHandleForHeapStart();
    m_DescriptorHandleIncrementSize = device->GetDescriptorHandleIncrementSize(m_HeapType);
    m_NumFreeHandles = m_NumDescriptorsInHeap;

    // Initialize the free lists
    AddNewBlock(0, m_NumFreeHandles);
}

D3D12_DESCRIPTOR_HEAP_TYPE DXDescriptorAllocatorPage::GetHeapType() const
{
    return m_HeapType;
}

uint32_t DXDescriptorAllocatorPage::NumFreeHandles() const
{
    return m_NumFreeHandles;
}

bool DXDescriptorAllocatorPage::HasSpace(uint32_t numDescriptors) const
{
    return m_FreeListBySize.lower_bound(numDescriptors) != m_FreeListBySize.end();
}

void DXDescriptorAllocatorPage::AddNewBlock(uint32_t offset, uint32_t numDescriptors)
{
    auto offsetIt = m_FreeListByOffset.emplace(offset, numDescriptors);
    auto sizeIt = m_FreeListBySize.emplace(numDescriptors, offsetIt.first);
    offsetIt.first->second.FreeListBySizeIt = sizeIt;
}

DXDescriptorAllocation DXDescriptorAllocatorPage::Allocate(uint32_t numDescriptors)
{
    std::lock_guard<std::mutex> lock(m_AllocationMutex);

    // There are less than the requested number of descriptors left in the heap.
    // Return a NULL descriptor and try another heap.
    if (numDescriptors > m_NumFreeHandles)
    {
        return DXDescriptorAllocation();
    }

    // Get the first block that is large enough to satisfy the request.
    auto smallestBlockIt = m_FreeListBySize.lower_bound(numDescriptors);
    if (smallestBlockIt == m_FreeListBySize.end())
    {
        // There was no free block that could satisfy the request.
        return DXDescriptorAllocation();
    }

    // The size of the smallest block that satisfies the request.
    auto blockSize = smallestBlockIt->first;

    // The pointer to the same entry in the FreeListByOffset map.
    auto offsetIt = smallestBlockIt->second;

    // The offset in the descriptor heap.
    auto offset = offsetIt->first;

    // Remove the existing free block from the free list.
    m_FreeListBySize.erase(smallestBlockIt);
    m_FreeListByOffset.erase(offsetIt);

    // Compute the new free block that results from splitting this block.
    auto newOffset = offset + numDescriptors;
    auto newSize = blockSize - numDescriptors;

    if (newSize > 0)
    {
        // If the allocation didn't exactly match the requested size,
        // return the left-over to the free list.
        AddNewBlock(newOffset, newSize);
    }

    // Decrement free handles.
    m_NumFreeHandles -= numDescriptors;

    return DXDescriptorAllocation(
        CD3DX12_CPU_DESCRIPTOR_HANDLE(m_BaseDescriptor, offset, m_DescriptorHandleIncrementSize),
        numDescriptors, m_DescriptorHandleIncrementSize, shared_from_this());
}

uint32_t DXDescriptorAllocatorPage::ComputeOffset(D3D12_CPU_DESCRIPTOR_HANDLE handle)
{
    return static_cast<uint32_t>(handle.ptr - m_BaseDescriptor.ptr) / m_DescriptorHandleIncrementSize;
}

void DXDescriptorAllocatorPage::Free(DXDescriptorAllocation&& descriptor, uint64_t frameNumber)
{
    // Compute the offset of the descriptor within the descriptor heap.
    auto offset = ComputeOffset(descriptor.GetDescriptorHandle());

    std::lock_guard<std::mutex> lock(m_AllocationMutex);

    // Don't add the block directly to the free list until the frame has completed.
    m_StaleDescriptors.emplace(offset, descriptor.GetNumHandles(), frameNumber);
}

void DXDescriptorAllocatorPage::FreeBlock(uint32_t offset, uint32_t numDescriptors)
{
    // Find the first element whose offset is greater than the specified offset.
    // This is the block that should appear after the block that is being freed.
    auto nextBlockIt = m_FreeListByOffset.upper_bound(offset);

    // Find the block that appears before the block being freed.
    auto prevBlockIt = nextBlockIt;
    // If it's not the first block in the list.
    if (prevBlockIt != m_FreeListByOffset.begin())
    {
        // Go to the previous block in the list.
        --prevBlockIt;
    }
    else
    {
        // Otherwise, just set it to the end of the list to indicate that no
        // block comes before the one being freed.
        prevBlockIt = m_FreeListByOffset.end();
    }

    // Add the number of free handles back to the heap.
    // This needs to be done before merging any blocks since merging
    // blocks modifies the numDescriptors variable.
    m_NumFreeHandles += numDescriptors;

    if (prevBlockIt != m_FreeListByOffset.end() &&
        offset == prevBlockIt->first + prevBlockIt->second.Size)
    {
        // The previous block is exactly behind the block that is to be freed.
        //
        // PrevBlock.Offset           Offset
        // |                          |
        // |<-----PrevBlock.Size----->|<------Size-------->|
        //

        // Increase the block size by the size of merging with the previous block.
        offset = prevBlockIt->first;
        numDescriptors += prevBlockIt->second.Size;

        // Remove the previous block from the free list.
        m_FreeListBySize.erase(prevBlockIt->second.FreeListBySizeIt);
        m_FreeListByOffset.erase(prevBlockIt);
    }

    if (nextBlockIt != m_FreeListByOffset.end() &&
        offset + numDescriptors == nextBlockIt->first)
    {
        // The next block is exactly in front of the block that is to be freed.
        //
        // Offset               NextBlock.Offset 
        // |                    |
        // |<------Size-------->|<-----NextBlock.Size----->|

        // Increase the block size by the size of merging with the next block.
        numDescriptors += nextBlockIt->second.Size;

        // Remove the next block from the free list.
        m_FreeListBySize.erase(nextBlockIt->second.FreeListBySizeIt);
        m_FreeListByOffset.erase(nextBlockIt);
    }

    // Add the freed block to the free list.
    AddNewBlock(offset, numDescriptors);
}

void DXDescriptorAllocatorPage::ReleaseStaleDescriptors(uint64_t frameNumber)
{
    std::lock_guard<std::mutex> lock(m_AllocationMutex);

    while (!m_StaleDescriptors.empty() && m_StaleDescriptors.front().FrameNumber <= frameNumber)
    {
        auto& staleDescriptor = m_StaleDescriptors.front();

        // The offset of the descriptor in the heap.
        auto offset = staleDescriptor.Offset;
        // The number of descriptors that were allocated.
        auto numDescriptors = staleDescriptor.Size;

        FreeBlock(offset, numDescriptors);

        m_StaleDescriptors.pop();
    }
}





DXUploadBuffer::DXUploadBuffer(size_t pageSize)
    : m_PageSize(pageSize)
{
}

DXUploadBuffer::~DXUploadBuffer()
{
}

DXUploadBuffer::Allocation DXUploadBuffer::Allocate(size_t sizeInBytes, size_t alignment, ID3D12Device* device)
{
    if (sizeInBytes > m_PageSize)
    {
        throw std::bad_alloc();
    }

    // If there is no current page, or the requested allocation exceeds the
    // remaining space in the current page, request a new page.
    if (!m_CurrentPage || !m_CurrentPage->HasSpace(sizeInBytes, alignment))
    {
        m_CurrentPage = RequestPage(device);
    }

    return m_CurrentPage->Allocate(sizeInBytes, alignment);
}

std::shared_ptr<DXUploadBuffer::Page> DXUploadBuffer::RequestPage(ID3D12Device* device)
{
    std::shared_ptr<Page> page;

    if (!m_AvailablePages.empty())
    {
        page = m_AvailablePages.front();
        m_AvailablePages.pop_front();
    }
    else
    {
        page = std::make_shared<Page>(m_PageSize, device);
        m_PagePool.push_back(page);
    }

    return page;
}

void DXUploadBuffer::Reset()
{
    m_CurrentPage = nullptr;
    // Reset all available pages.
    m_AvailablePages = m_PagePool;

    for (auto page : m_AvailablePages)
    {
        // Reset the page for new allocations.
        page->Reset();
    }
}

DXUploadBuffer::Page::Page(size_t sizeInBytes, ID3D12Device* device)
    : m_PageSize(sizeInBytes)
    , m_Offset(0)
    , m_CPUPtr(nullptr)
    , m_GPUPtr(D3D12_GPU_VIRTUAL_ADDRESS(0))
{

    dx12_check(device->CreateCommittedResource(
        &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
        D3D12_HEAP_FLAG_NONE,
        &CD3DX12_RESOURCE_DESC::Buffer(m_PageSize),
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&m_d3d12Resource)
    ));

    m_GPUPtr = m_d3d12Resource->GetGPUVirtualAddress();
    m_d3d12Resource->Map(0, nullptr, &m_CPUPtr);
}

DXUploadBuffer::Page::~Page()
{
    m_d3d12Resource->Unmap(0, nullptr);
    m_CPUPtr = nullptr;
    m_GPUPtr = D3D12_GPU_VIRTUAL_ADDRESS(0);
}

bool DXUploadBuffer::Page::HasSpace(size_t sizeInBytes, size_t alignment) const
{
    size_t alignedSize = AlignUp(sizeInBytes, alignment);
    size_t alignedOffset = AlignUp(m_Offset, alignment);

    return alignedOffset + alignedSize <= m_PageSize;
}

DXUploadBuffer::Allocation DXUploadBuffer::Page::Allocate(size_t sizeInBytes, size_t alignment)
{
    if (!HasSpace(sizeInBytes, alignment))
    {
        // Can't allocate space from page.
        throw std::bad_alloc();
    }

    size_t alignedSize = AlignUp(sizeInBytes, alignment);
    m_Offset = AlignUp(m_Offset, alignment);

    Allocation allocation;
    allocation.CPU = static_cast<uint8_t*>(m_CPUPtr) + m_Offset;
    allocation.GPU = m_GPUPtr + m_Offset;

    m_Offset += alignedSize;

    return allocation;
}

void DXUploadBuffer::Page::Reset()
{
    m_Offset = 0;
}



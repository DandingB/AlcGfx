#pragma once
#include "../GfxApiBase.h"
#include "d3dx12.h"
#include <cassert>
#include <map>
#include <algorithm>
#include <D3Dcompiler.h>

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

    case AlcPixelFormat::D32_Float:
        outResourceFormat = DXGI_FORMAT_R32_TYPELESS;
        outSrvFormat = DXGI_FORMAT_R32_FLOAT;   // if ShaderRead is set
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_D32_FLOAT;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC1_UNORM:
        outResourceFormat = DXGI_FORMAT_BC1_UNORM;
        outSrvFormat = DXGI_FORMAT_BC1_UNORM;   // if ShaderRead is set
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC2_UNORM:
        outResourceFormat = DXGI_FORMAT_BC2_UNORM;
        outSrvFormat = DXGI_FORMAT_BC2_UNORM;   // if ShaderRead is set
        outRtvFormat = DXGI_FORMAT_UNKNOWN;
        outDsvFormat = DXGI_FORMAT_UNKNOWN;
        outUavFormat = DXGI_FORMAT_UNKNOWN;
        break;

    case AlcPixelFormat::BC3_UNORM:
        outResourceFormat = DXGI_FORMAT_BC3_UNORM;
        outSrvFormat = DXGI_FORMAT_BC3_UNORM;   // if ShaderRead is set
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

D3D12_HEAP_TYPE ConvertHeapType(AlcAccess access)
{
    switch (access)
    {
    case Private: return D3D12_HEAP_TYPE_DEFAULT;
    case Shared:  return D3D12_HEAP_TYPE_UPLOAD; // simple model: CPU-updated textures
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

void FillResourceDesc(
    const AlcTextureDesc& inDesc,
    DXGI_FORMAT resourceFormat,
    D3D12_RESOURCE_FLAGS resourceFlags,
    D3D12_RESOURCE_DESC& outDesc)
{
    outDesc = {};
    outDesc.Dimension = (inDesc.type == AlcTextureDesc::TextureType3D)
        ? D3D12_RESOURCE_DIMENSION_TEXTURE3D
        : D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    outDesc.Alignment = 0;
    outDesc.Width = inDesc.width;
    outDesc.Height = inDesc.height;
    outDesc.MipLevels = static_cast<UINT16>(inDesc.mipmapLevelCount);
    outDesc.Format = resourceFormat;
    outDesc.SampleDesc.Quality = 0;
    outDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    outDesc.Flags = resourceFlags;

    if (outDesc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE3D)
    {
        outDesc.DepthOrArraySize = static_cast<UINT16>(inDesc.depth);
        outDesc.SampleDesc.Count = 1;
    }
    else
    {
        // 2D variants
        switch (inDesc.type)
        {
        case AlcTextureDesc::TextureType2D:
            outDesc.DepthOrArraySize = 1;
            outDesc.SampleDesc.Count = 1;
            break;

        case AlcTextureDesc::TextureType2DArray:
            outDesc.DepthOrArraySize = static_cast<UINT16>(inDesc.arraySize);
            outDesc.SampleDesc.Count = 1;
            break;

        case AlcTextureDesc::TextureType2DMultisample:
            outDesc.DepthOrArraySize = static_cast<UINT16>(inDesc.arraySize == 0 ? 1u : inDesc.arraySize);
            outDesc.SampleDesc.Count = (inDesc.sampleCount == 0 ? 1u : inDesc.sampleCount);
            break;

        case AlcTextureDesc::TextureTypeCube:
            // arraySize is number of cubes; each cube has 6 faces.
            outDesc.DepthOrArraySize = static_cast<UINT16>(inDesc.arraySize * 6u);
            outDesc.SampleDesc.Count = 1;
            break;

        default:
            outDesc.DepthOrArraySize = 1;
            outDesc.SampleDesc.Count = 1;
            break;
        }
    }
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

static D3D12_SHADER_VISIBILITY MapVisibility(AlcShaderStage stages)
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

static void ToD3d12RootSignature(const AlcBindingLayout& bindingLayout, std::vector<D3D12_ROOT_PARAMETER>& outRootParameters, std::vector<D3D12_DESCRIPTOR_RANGE>& outRanges, 
    D3d12RootParameterMappings& outParameterMappings, D3d12BindingLayoutMappings& outBindingLayoutMappings)
{

    // Root parameters (ordered exactly as they will be put into the root signature)
    outRootParameters.reserve(bindingLayout.size());
    outRanges.reserve(bindingLayout.size());
    outParameterMappings.clear();

    std::map<uint32_t, std::pair<std::vector<D3D12_DESCRIPTOR_RANGE>, std::vector<uint32_t>>> rangesByVisibility;

    for (uint32_t bindingIndex = 0; bindingIndex < static_cast<uint32_t>(bindingLayout.size()); ++bindingIndex)
    {
        const AlcBindingDesc& b = bindingLayout[bindingIndex];

        // CBV: read-only Buffer => top-level CBV root parameter
        if (b.type == AlcBindingType::Buffer && b.access == AlcShaderAccess::Read)
        {
            D3D12_ROOT_PARAMETER rp = {};
            rp.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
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
                if (b.access == AlcShaderAccess::Read)
                    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
                else
                    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
            }
            else if (b.type == AlcBindingType::Sampler)
            {
                range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
            }
            else // Buffer + ReadWrite
            {
                range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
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

#include "d3d12.h"

#include "d3d12helper.h"
#include "d3dx12.h"

#include <cassert>
#include <map>
#include <algorithm>
#include <unordered_map>
#include <functional>
#include <D3Dcompiler.h>

#include <pix3.h>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")


static const DXGI_FORMAT s_D3d12PixelFormatMap[] =
{
    DXGI_FORMAT_UNKNOWN,
    DXGI_FORMAT_R8G8B8A8_UNORM,
    DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,
    DXGI_FORMAT_R32G32B32A32_FLOAT,
    DXGI_FORMAT_R16G16B16A16_FLOAT,
    DXGI_FORMAT_D32_FLOAT,
    DXGI_FORMAT_BC3_UNORM,
};

static const DXGI_FORMAT s_D3d12VertexFormatMap[] =
{
    DXGI_FORMAT_UNKNOWN,
    DXGI_FORMAT_R32_FLOAT,
    DXGI_FORMAT_R32G32_FLOAT,
    DXGI_FORMAT_R32G32B32_FLOAT,
    DXGI_FORMAT_R32G32B32A32_FLOAT,

    DXGI_FORMAT_R32_SINT,
    DXGI_FORMAT_R32G32_SINT,
    DXGI_FORMAT_R32G32B32_SINT,
    DXGI_FORMAT_R32G32B32A32_SINT,

};

static const uint8_t s_D3d12VertexFormatSize[] =
{
    0,
    1 * sizeof(float),
    2 * sizeof(float),
    3 * sizeof(float),
    4 * sizeof(float),

    1 * sizeof(int32_t),
    2 * sizeof(int32_t),
    3 * sizeof(int32_t),
    4 * sizeof(int32_t),
};


static const D3D12_RESOURCE_STATES s_D3d12ResourceStateMap[] =
{
    D3D12_RESOURCE_STATE_COMMON,
    D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE,
    D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
    D3D12_RESOURCE_STATE_RENDER_TARGET,
    D3D12_RESOURCE_STATE_PRESENT,
};



static const D3D12_BLEND s_D3d12BlendMap[] =
{
    D3D12_BLEND_ZERO,
    D3D12_BLEND_ONE,
    D3D12_BLEND_SRC_COLOR,
    D3D12_BLEND_INV_SRC_COLOR,
    D3D12_BLEND_SRC_ALPHA,
    D3D12_BLEND_INV_SRC_ALPHA,
    D3D12_BLEND_DEST_ALPHA,
    D3D12_BLEND_INV_DEST_ALPHA,
    D3D12_BLEND_DEST_COLOR,
    D3D12_BLEND_INV_DEST_COLOR,
	D3D12_BLEND_SRC_ALPHA_SAT,
};

static const D3D12_BLEND_OP s_D3d12BlendOpMap[] =
{
    D3D12_BLEND_OP_ADD,
    D3D12_BLEND_OP_SUBTRACT,
    D3D12_BLEND_OP_REV_SUBTRACT,
    D3D12_BLEND_OP_MIN,
	D3D12_BLEND_OP_MAX,
};



//#define dx12_assert(cond, fname) { wilog_assert(cond, "DX12 error: %s failed with %s (%s:%d)", fname, wi::helper::GetPlatformErrorString(hr).c_str(), relative_path(__FILE__), __LINE__); }
//#define dx12_check(call) [&]() { dx12_assert(SUCCEEDED(call), extract_function_name(#call).c_str()); return hr; }()

#define dx12_check(call) { if(!SUCCEEDED(call)) { __debugbreak(); } }


D3d12Buffer::D3d12Buffer(const AlcBufferDesc& desc, ID3D12Device* device)
{
    m_CPUPtr = nullptr;
    m_GPUPtr = 0;
    m_Size = desc.size;

    dx12_check(device->CreateCommittedResource(
        &CD3DX12_HEAP_PROPERTIES(desc.access == AlcAccess::Private ? D3D12_HEAP_TYPE_DEFAULT : D3D12_HEAP_TYPE_UPLOAD),
        D3D12_HEAP_FLAG_NONE,
        &CD3DX12_RESOURCE_DESC::Buffer(desc.size),
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&m_Resource)
    ));

    m_GPUPtr = m_Resource->GetGPUVirtualAddress();
    m_Resource->Map(0, nullptr, &m_CPUPtr);
}

D3d12Buffer::~D3d12Buffer()
{
    m_Resource->Unmap(0, nullptr);
    m_Resource.Reset();
}


D3d12Texture::D3d12Texture(const AlcTextureDesc& desc, ID3D12Device* device)
{
    m_currentState = D3D12_RESOURCE_STATE_COMMON;

    m_srvCpu.ptr = 0;
    //m_srvGpu.ptr = 0;
    m_uavCpu.ptr = 0;
    //m_uavGpu.ptr = 0;
    m_rtvCpu.ptr = 0;
    m_dsvCpu.ptr = 0;


    assert(device);
    m_Desc = desc;

    assert(desc.width > 0);
    assert(desc.height > 0);
    assert(desc.mipmapLevelCount >= 1);

    // Some basic sanity for types:
    if (desc.type == AlcTextureDesc::TextureType3D)
    {
        assert(desc.depth > 0);
        assert(desc.sampleCount <= 1 && "3D textures cannot be multisampled");
    }
    if (desc.type == AlcTextureDesc::TextureTypeCube)
    {
        assert(desc.width == desc.height && "Cube textures must be square");
        assert(desc.sampleCount <= 1 && "Cube MSAA not supported in this implementation");
    }

    // Convert pixel format to DXGI formats (resource + views).
    DXGI_FORMAT resourceFmt = DXGI_FORMAT_UNKNOWN;
    DXGI_FORMAT srvFmt = DXGI_FORMAT_UNKNOWN;
    DXGI_FORMAT rtvFmt = DXGI_FORMAT_UNKNOWN;
    DXGI_FORMAT dsvFmt = DXGI_FORMAT_UNKNOWN;
    DXGI_FORMAT uavFmt = DXGI_FORMAT_UNKNOWN;

    ConvertPixelFormat(desc.pixelFormat, resourceFmt, srvFmt, rtvFmt, dsvFmt, uavFmt);

    m_resourceFormat = resourceFmt;
    m_srvFormat = srvFmt;
    m_rtvFormat = rtvFmt;
    m_dsvFormat = dsvFmt;
    m_uavFormat = uavFmt;

    // Usage bits
    const uint32_t usage = static_cast<uint32_t>(desc.usage);
    const bool wantSrv = (usage & ShaderRead) != 0 && srvFmt != DXGI_FORMAT_UNKNOWN;
    const bool wantUav = (usage & ShaderWrite) != 0 && uavFmt != DXGI_FORMAT_UNKNOWN;
    const bool wantRtv = (usage & RenderTarget) != 0 && rtvFmt != DXGI_FORMAT_UNKNOWN;
    const bool wantDsv = (usage & DepthStencil) != 0 && dsvFmt != DXGI_FORMAT_UNKNOWN;

    // Basic validation: depth textures should use D32_Float + DepthStencil usage.
    if (wantDsv)
    {
        assert(desc.pixelFormat == AlcPixelFormat::D32_Float && "DepthStencil usage requires D32_Float in this implementation");
    }

    // For simplicity, no "render target depth" combo in this sample.
    if (wantDsv)
    {
        assert(!wantRtv && "DepthStencil + RenderTarget combination not supported on same resource in this implementation");
        assert(!wantUav && "DepthStencil + ShaderWrite (UAV) not supported in this implementation");
    }

    // Shared (CPU-visible) textures are restricted in this implementation.
    if (desc.access == Shared)
    {
        assert(!wantRtv && !wantDsv && !wantUav &&
            "Shared textures are upload-only in this implementation; "
            "don't use them as RT/DS/UAV.");
    }

    D3D12_RESOURCE_FLAGS resourceFlags = CalcResourceFlags(desc);
    D3D12_HEAP_TYPE heapType = ConvertHeapType(desc.access);

    // Describe the resource
    D3D12_RESOURCE_DESC texDesc{};
    FillResourceDesc(desc, resourceFmt, resourceFlags, texDesc);

    // Optional clear value for RT/DS
    D3D12_CLEAR_VALUE clearValue{};
    const bool isRT = (resourceFlags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) != 0;
    const bool isDS = (resourceFlags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) != 0;
    const D3D12_CLEAR_VALUE* pClearValue = nullptr;

    if (isRT && rtvFmt != DXGI_FORMAT_UNKNOWN)
    {
        clearValue.Format = rtvFmt;
        clearValue.Color[0] = 0.0f;
        clearValue.Color[1] = 0.0f;
        clearValue.Color[2] = 0.0f;
        clearValue.Color[3] = 1.0f;
        pClearValue = &clearValue;
    }
    else if (isDS && dsvFmt != DXGI_FORMAT_UNKNOWN)
    {
        clearValue.Format = dsvFmt;
        clearValue.DepthStencil.Depth = 1.0f;
        clearValue.DepthStencil.Stencil = 0;
        pClearValue = &clearValue;
    }

    // Heap props
    D3D12_HEAP_PROPERTIES heapProps{};
    heapProps.Type = heapType;
    heapProps.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heapProps.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    heapProps.CreationNodeMask = 1;
    heapProps.VisibleNodeMask = 1;

    D3D12_RESOURCE_STATES initialState =
        CalcInitialState(desc, wantUav, wantRtv, wantDsv, heapType);

    dx12_check(device->CreateCommittedResource(
        &heapProps,
        D3D12_HEAP_FLAG_NONE,
        &texDesc,
        initialState,
        pClearValue,
        IID_PPV_ARGS(&m_resource)
    ));

    m_currentState = initialState;

    // -------------------------------------------------------------------------
    // SRV / UAV heap + views
    // -------------------------------------------------------------------------
    if (wantSrv || wantUav)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        heapDesc.NumDescriptors = (wantSrv ? 1u : 0u) + (wantUav ? 1u : 0u);

        dx12_check(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_srvUavHeap)));

        const UINT incSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        D3D12_CPU_DESCRIPTOR_HANDLE cpuStart = m_srvUavHeap->GetCPUDescriptorHandleForHeapStart();
        //D3D12_GPU_DESCRIPTOR_HANDLE gpuStart = m_srvUavHeap->GetGPUDescriptorHandleForHeapStart();

        UINT index = 0;

        // --- SRV ---
        if (wantSrv)
        {
            m_srvCpu.ptr = cpuStart.ptr + SIZE_T(index) * incSize;
            //m_srvGpu.ptr = gpuStart.ptr + UINT64(index) * incSize;

            D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format = srvFmt;
            srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

            switch (desc.type)
            {
            case AlcTextureDesc::TextureType2D:
                srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
                srvDesc.Texture2D.MostDetailedMip = 0;
                srvDesc.Texture2D.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                srvDesc.Texture2D.PlaneSlice = 0;
                srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;
                break;

            case AlcTextureDesc::TextureType2DArray:
                srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
                srvDesc.Texture2DArray.MostDetailedMip = 0;
                srvDesc.Texture2DArray.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                srvDesc.Texture2DArray.FirstArraySlice = 0;
                srvDesc.Texture2DArray.ArraySize = static_cast<UINT>(desc.arraySize);
                srvDesc.Texture2DArray.PlaneSlice = 0;
                srvDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;
                break;

            case AlcTextureDesc::TextureType2DMultisample:
                if (desc.arraySize > 1)
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY;
                    srvDesc.Texture2DMSArray.FirstArraySlice = 0;
                    srvDesc.Texture2DMSArray.ArraySize = static_cast<UINT>(desc.arraySize);
                }
                else
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
                }
                break;

            case AlcTextureDesc::TextureTypeCube:
                if (desc.arraySize > 1)
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
                    srvDesc.TextureCubeArray.MostDetailedMip = 0;
                    srvDesc.TextureCubeArray.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                    srvDesc.TextureCubeArray.First2DArrayFace = 0;
                    srvDesc.TextureCubeArray.NumCubes = static_cast<UINT>(desc.arraySize);
                    srvDesc.TextureCubeArray.ResourceMinLODClamp = 0.0f;
                }
                else
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
                    srvDesc.TextureCube.MostDetailedMip = 0;
                    srvDesc.TextureCube.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                    srvDesc.TextureCube.ResourceMinLODClamp = 0.0f;
                }
                break;

            case AlcTextureDesc::TextureType3D:
                srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
                srvDesc.Texture3D.MostDetailedMip = 0;
                srvDesc.Texture3D.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                srvDesc.Texture3D.ResourceMinLODClamp = 0.0f;
                break;

            default:
                break;
            }

            device->CreateShaderResourceView(m_resource.Get(), &srvDesc, m_srvCpu);
            ++index;
        }

        // --- UAV ---
        if (wantUav)
        {
            assert(desc.sampleCount <= 1 && "UAVs are not supported on MSAA textures");

            m_uavCpu.ptr = cpuStart.ptr + SIZE_T(index) * incSize;
            //m_uavGpu.ptr = gpuStart.ptr + UINT64(index) * incSize;

            D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
            uavDesc.Format = uavFmt;

            switch (desc.type)
            {
            case AlcTextureDesc::TextureType2D:
                uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
                uavDesc.Texture2D.MipSlice = 0;
                uavDesc.Texture2D.PlaneSlice = 0;
                break;

            case AlcTextureDesc::TextureType2DArray:
                uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
                uavDesc.Texture2DArray.MipSlice = 0;
                uavDesc.Texture2DArray.FirstArraySlice = 0;
                uavDesc.Texture2DArray.ArraySize = static_cast<UINT>(desc.arraySize);
                uavDesc.Texture2DArray.PlaneSlice = 0;
                break;

            case AlcTextureDesc::TextureTypeCube:
                // RWTexture2DArray in HLSL, since RWTextureCube isn't a thing.
                uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2DARRAY;
                uavDesc.Texture2DArray.MipSlice = 0;
                uavDesc.Texture2DArray.FirstArraySlice = 0;
                uavDesc.Texture2DArray.ArraySize = static_cast<UINT>(desc.arraySize * 6);
                uavDesc.Texture2DArray.PlaneSlice = 0;
                break;

            case AlcTextureDesc::TextureType3D:
                uavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE3D;
                uavDesc.Texture3D.MipSlice = 0;
                uavDesc.Texture3D.FirstWSlice = 0;
                uavDesc.Texture3D.WSize = static_cast<UINT>(desc.depth);
                break;

            default:
                // No UAV for MSAA or unsupported types.
                break;
            }

            device->CreateUnorderedAccessView(m_resource.Get(), nullptr, &uavDesc, m_uavCpu);
        }
    }

    // -------------------------------------------------------------------------
    // RTV
    // -------------------------------------------------------------------------
    if (wantRtv)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        heapDesc.NumDescriptors = 1;

        dx12_check(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_rtvHeap)));
        //if (FAILED(hr))
        //    return false;

        m_rtvCpu = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

        D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
        rtvDesc.Format = rtvFmt;

        switch (desc.type)
        {
        case AlcTextureDesc::TextureType2D:
            if (desc.sampleCount > 1)
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
            }
            else
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
                rtvDesc.Texture2D.MipSlice = 0;
                rtvDesc.Texture2D.PlaneSlice = 0;
            }
            break;

        case AlcTextureDesc::TextureType2DArray:
            if (desc.sampleCount > 1)
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
                rtvDesc.Texture2DMSArray.FirstArraySlice = 0;
                rtvDesc.Texture2DMSArray.ArraySize = static_cast<UINT>(desc.arraySize);
            }
            else
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
                rtvDesc.Texture2DArray.MipSlice = 0;
                rtvDesc.Texture2DArray.FirstArraySlice = 0;
                rtvDesc.Texture2DArray.ArraySize = static_cast<UINT>(desc.arraySize);
                rtvDesc.Texture2DArray.PlaneSlice = 0;
            }
            break;

        case AlcTextureDesc::TextureType2DMultisample:
            if (desc.arraySize > 1)
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
                rtvDesc.Texture2DMSArray.FirstArraySlice = 0;
                rtvDesc.Texture2DMSArray.ArraySize = static_cast<UINT>(desc.arraySize);
            }
            else
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
            }
            break;

        case AlcTextureDesc::TextureTypeCube:
            // As 2D array (6 faces per cube).
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
            rtvDesc.Texture2DArray.MipSlice = 0;
            rtvDesc.Texture2DArray.FirstArraySlice = 0;
            rtvDesc.Texture2DArray.ArraySize = static_cast<UINT>(desc.arraySize * 6);
            rtvDesc.Texture2DArray.PlaneSlice = 0;
            break;

        case AlcTextureDesc::TextureType3D:
            rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE3D;
            rtvDesc.Texture3D.MipSlice = 0;
            rtvDesc.Texture3D.FirstWSlice = 0;
            rtvDesc.Texture3D.WSize = static_cast<UINT>(desc.depth);
            break;

        default:
            break;
        }

        device->CreateRenderTargetView(m_resource.Get(), &rtvDesc, m_rtvCpu);
    }

    // -------------------------------------------------------------------------
    // DSV
    // -------------------------------------------------------------------------
    if (wantDsv)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        heapDesc.NumDescriptors = 1;

        dx12_check(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_dsvHeap)));
        //if (FAILED(hr))
        //    return false;

        m_dsvCpu = m_dsvHeap->GetCPUDescriptorHandleForHeapStart();

        D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
        dsvDesc.Format = dsvFmt;
        dsvDesc.Flags = D3D12_DSV_FLAG_NONE;

        switch (desc.type)
        {
        case AlcTextureDesc::TextureType2D:
            if (desc.sampleCount > 1)
            {
                dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
            }
            else
            {
                dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
                dsvDesc.Texture2D.MipSlice = 0;
            }
            break;

        case AlcTextureDesc::TextureType2DArray:
        case AlcTextureDesc::TextureTypeCube: // as 2D array of faces
            if (desc.sampleCount > 1)
            {
                dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMSARRAY;
                dsvDesc.Texture2DMSArray.FirstArraySlice = 0;
                dsvDesc.Texture2DMSArray.ArraySize =
                    static_cast<UINT>(desc.type == AlcTextureDesc::TextureTypeCube
                        ? desc.arraySize * 6
                        : desc.arraySize);
            }
            else
            {
                dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
                dsvDesc.Texture2DArray.MipSlice = 0;
                dsvDesc.Texture2DArray.FirstArraySlice = 0;
                dsvDesc.Texture2DArray.ArraySize =
                    static_cast<UINT>(desc.type == AlcTextureDesc::TextureTypeCube
                        ? desc.arraySize * 6
                        : desc.arraySize);
            }
            break;

        case AlcTextureDesc::TextureType2DMultisample:
            if (desc.arraySize > 1)
            {
                dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMSARRAY;
                dsvDesc.Texture2DMSArray.FirstArraySlice = 0;
                dsvDesc.Texture2DMSArray.ArraySize = static_cast<UINT>(desc.arraySize);
            }
            else
            {
                dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
            }
            break;

        default:
            // No 3D DSVs.
            assert(false && "DSV only supported for 2D/2DArray/2DMS/Cube");
            break;
        }

        device->CreateDepthStencilView(m_resource.Get(), &dsvDesc, m_dsvCpu);
    }

}

D3d12Texture::D3d12Texture(ID3D12Resource* existingResource, const AlcTextureDesc& desc, D3D12_RESOURCE_STATES initialState, ID3D12Device* device)
{
    assert(device);
    assert(existingResource);

    m_Desc = desc;

    // Swapchain is always 2D in this implementation.
    assert(desc.type == AlcTextureDesc::TextureType2D ||
        desc.type == AlcTextureDesc::TextureType2DMultisample);

    // Get actual resource description from DXGI.
    D3D12_RESOURCE_DESC nativeDesc = existingResource->GetDesc();

    // Basic sanity (you can relax these if you want).
    assert(nativeDesc.Dimension == D3D12_RESOURCE_DIMENSION_TEXTURE2D);
    assert(desc.width == 0 || desc.width == nativeDesc.Width);
    assert(desc.height == 0 || desc.height == nativeDesc.Height);

    const UINT nativeSampleCount = nativeDesc.SampleDesc.Count;
    const UINT nativeArraySize = nativeDesc.DepthOrArraySize;

    // Store COM pointer (we don't "own" the swapchain itself, but
    // it's fine to hold a ref to the buffer resource).
    m_resource = existingResource;
    m_currentState = initialState;

    // Swapchain buffer format is fixed & typed.
    // We just treat it as both RTV and SRV format (if ShaderRead is set).
    m_resourceFormat = nativeDesc.Format;
    m_rtvFormat = nativeDesc.Format;
    m_dsvFormat = DXGI_FORMAT_UNKNOWN;
    m_uavFormat = DXGI_FORMAT_UNKNOWN;
    m_srvFormat = DXGI_FORMAT_UNKNOWN; // maybe set below

    const uint32_t usage = static_cast<uint32_t>(desc.usage);
    const bool wantSrv = (usage & ShaderRead) != 0;
    const bool wantRtv = (usage & RenderTarget) != 0;

    // No UAV / DSV on swapchain.
    const bool wantUav = false;
    const bool wantDsv = false;

    assert(wantRtv && "Swapchain backbuffer should have RenderTarget usage");

    if (wantSrv)
        m_srvFormat = nativeDesc.Format;   // must match typed resource

    // ---------------------------------------------------------------------
    // SRV / UAV heap + SRV (if ShaderRead)
    // ---------------------------------------------------------------------
    if (wantSrv || wantUav)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        heapDesc.NumDescriptors = (wantSrv ? 1u : 0u); // no UAV here

        dx12_check(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_srvUavHeap)));

        UINT incSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        D3D12_CPU_DESCRIPTOR_HANDLE cpuStart = m_srvUavHeap->GetCPUDescriptorHandleForHeapStart();
        //D3D12_GPU_DESCRIPTOR_HANDLE gpuStart = m_srvUavHeap->GetGPUDescriptorHandleForHeapStart();

        UINT index = 0;

        if (wantSrv)
        {
            m_srvCpu.ptr = cpuStart.ptr + SIZE_T(index) * incSize;
            //m_srvGpu.ptr = gpuStart.ptr + UINT64(index) * incSize;

            D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format = m_srvFormat;
            srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

            if (nativeSampleCount > 1)
            {
                if (nativeArraySize > 1)
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY;
                    srvDesc.Texture2DMSArray.FirstArraySlice = 0;
                    srvDesc.Texture2DMSArray.ArraySize = nativeArraySize;
                }
                else
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
                }
            }
            else
            {
                if (nativeArraySize > 1)
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
                    srvDesc.Texture2DArray.MostDetailedMip = 0;
                    srvDesc.Texture2DArray.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                    srvDesc.Texture2DArray.FirstArraySlice = 0;
                    srvDesc.Texture2DArray.ArraySize = nativeArraySize;
                    srvDesc.Texture2DArray.PlaneSlice = 0;
                    srvDesc.Texture2DArray.ResourceMinLODClamp = 0.0f;
                }
                else
                {
                    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
                    srvDesc.Texture2D.MostDetailedMip = 0;
                    srvDesc.Texture2D.MipLevels = static_cast<UINT>(desc.mipmapLevelCount);
                    srvDesc.Texture2D.PlaneSlice = 0;
                    srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;
                }
            }

            device->CreateShaderResourceView(m_resource.Get(), &srvDesc, m_srvCpu);
            ++index;
        }

        // No UAV (swapchain buffer wasn't created with ALLOW_UNORDERED_ACCESS)
        m_uavCpu.ptr = 0;
        //m_uavGpu.ptr = 0;
    }

    // ---------------------------------------------------------------------
    // RTV heap + RTV (for rendering)
    // ---------------------------------------------------------------------
    if (wantRtv)
    {
        D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
        heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        heapDesc.NumDescriptors = 1;

        dx12_check(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_rtvHeap)));

        m_rtvCpu = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

        D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
        rtvDesc.Format = m_rtvFormat;

        if (nativeSampleCount > 1)
        {
            if (nativeArraySize > 1)
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
                rtvDesc.Texture2DMSArray.FirstArraySlice = 0;
                rtvDesc.Texture2DMSArray.ArraySize = nativeArraySize;
            }
            else
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
            }
        }
        else
        {
            if (nativeArraySize > 1)
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
                rtvDesc.Texture2DArray.MipSlice = 0;
                rtvDesc.Texture2DArray.FirstArraySlice = 0;
                rtvDesc.Texture2DArray.ArraySize = nativeArraySize;
                rtvDesc.Texture2DArray.PlaneSlice = 0;
            }
            else
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
                rtvDesc.Texture2D.MipSlice = 0;
                rtvDesc.Texture2D.PlaneSlice = 0;
            }
        }

        device->CreateRenderTargetView(m_resource.Get(), &rtvDesc, m_rtvCpu);
    }

    // No DSV for swapchain
    m_dsvHeap.Reset();
    m_dsvCpu.ptr = 0;
}

D3d12Texture::~D3d12Texture()
{
    m_resource.Reset();
    m_srvUavHeap.Reset();
    m_rtvHeap.Reset();
    m_dsvHeap.Reset();
}


D3d12PipelineState::D3d12PipelineState(const AlcGraphicsPipelineDesc& desc, ID3D12Device* device)
{
    m_BindingLayout = desc.bindingLayout;
    m_VertexStride = 0;

    D3D12_STATIC_SAMPLER_DESC sampler = {};
    //sampler.Filter = D3D12_FILTER_COMPARISON_MIN_LINEAR_MAG_MIP_POINT;
    sampler.Filter = D3D12_FILTER_ANISOTROPIC;
    sampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    sampler.MipLODBias = 0;
    sampler.MaxAnisotropy = 4;
    sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
    sampler.MinLOD = 0.0f;
    sampler.MaxLOD = D3D12_FLOAT32_MAX;
    sampler.ShaderRegister = 0;
    sampler.RegisterSpace = 0;
    sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;


    std::vector<D3D12_DESCRIPTOR_RANGE> allRanges;
    std::vector<D3D12_ROOT_PARAMETER> rootParameters;
    ToD3d12RootSignature(desc.bindingLayout, rootParameters, allRanges, m_RootParameterMap, m_BindingLayoutMap);

    D3D12_ROOT_SIGNATURE_DESC rootSigDesc = {};
    rootSigDesc.NumParameters = static_cast<UINT>(rootParameters.size());
    rootSigDesc.pParameters = rootParameters.data();
    rootSigDesc.NumStaticSamplers = 1;
    rootSigDesc.pStaticSamplers = &sampler;
    rootSigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    ComPtr<ID3DBlob> serialized;
    ComPtr<ID3DBlob> error;
    HRESULT hr = D3D12SerializeRootSignature(&rootSigDesc,
        D3D_ROOT_SIGNATURE_VERSION_1,
        &serialized,
        &error);
    if (FAILED(hr))
    {
        if (error)
        {
            OutputDebugStringA(static_cast<const char*>(error->GetBufferPointer()));
        }
    }

    dx12_check(device->CreateRootSignature(0, serialized->GetBufferPointer(), serialized->GetBufferSize(), IID_PPV_ARGS(&m_RootSignature)));

    std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;
    for (int i = 0; i < desc.inputLayout.size(); i++)
    {
        const AlcElement& element = desc.inputLayout[i];
        D3D12_INPUT_ELEMENT_DESC d3d12Element;
        d3d12Element.SemanticName = element.semanticName.c_str();
        d3d12Element.SemanticIndex = 0;
        d3d12Element.Format = s_D3d12VertexFormatMap[element.format];
        d3d12Element.InputSlot = 0;
        d3d12Element.AlignedByteOffset = D3D12_APPEND_ALIGNED_ELEMENT;
        d3d12Element.InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
        d3d12Element.InstanceDataStepRate = 0;
        inputElements.push_back(d3d12Element);

        m_VertexStride += s_D3d12VertexFormatSize[element.format];
    }

    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = {};
    inputLayoutDesc.NumElements = (UINT)inputElements.size();
    inputLayoutDesc.pInputElementDescs = inputElements.data();


    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.InputLayout = inputLayoutDesc;
    psoDesc.pRootSignature = m_RootSignature.Get();
    psoDesc.VS.pShaderBytecode = desc.vertexShader->GetData();
    psoDesc.VS.BytecodeLength = desc.vertexShader->GetSizeBytes();
    psoDesc.PS.pShaderBytecode = desc.pixelShader->GetData();
    psoDesc.PS.BytecodeLength = desc.pixelShader->GetSizeBytes();
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    //psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.BlendState.IndependentBlendEnable = FALSE;
	psoDesc.BlendState.AlphaToCoverageEnable = FALSE;

    if (desc.depthStencil)
    {
        psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
        psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    }

    psoDesc.NumRenderTargets = (UINT)desc.renderTargets.size();

    for (int i = 0; i < desc.renderTargets.size(); i++)
    {
		AlcRenderTargetDesc rtDesc = desc.renderTargets[i];

        psoDesc.RTVFormats[i] = s_D3d12PixelFormatMap[static_cast<uint32_t>(rtDesc.format)];

		D3D12_RENDER_TARGET_BLEND_DESC& rtBlendDesc = psoDesc.BlendState.RenderTarget[i]; 

        rtBlendDesc.BlendEnable = rtDesc.blendEnable ? TRUE : FALSE;
        rtBlendDesc.LogicOpEnable = FALSE;
        rtBlendDesc.SrcBlend = s_D3d12BlendMap[static_cast<uint32_t>(rtDesc.srcBlend)];
        rtBlendDesc.DestBlend = s_D3d12BlendMap[static_cast<uint32_t>(rtDesc.destBlend)];
        rtBlendDesc.BlendOp = s_D3d12BlendOpMap[static_cast<uint32_t>(rtDesc.blendOp)];
        rtBlendDesc.SrcBlendAlpha = s_D3d12BlendMap[static_cast<uint32_t>(rtDesc.srcBlendAlpha)];
        rtBlendDesc.DestBlendAlpha = s_D3d12BlendMap[static_cast<uint32_t>(rtDesc.destBlendAlpha)];
        rtBlendDesc.BlendOpAlpha = s_D3d12BlendOpMap[static_cast<uint32_t>(rtDesc.blendOpAlpha)];
        rtBlendDesc.LogicOp = D3D12_LOGIC_OP_NOOP;
        rtBlendDesc.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

    }

    dx12_check(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&m_PipelineState)));
}

D3d12PipelineState::D3d12PipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, ID3D12Device* device)
{
    m_BindingLayout = bindingLayout;

    //ComPtr<ID3DBlob> errorBuff;
    //ComPtr<ID3DBlob> computeShader;
    //D3DCompileFromFile(L"Compute.hlsl", nullptr, nullptr, "main", "cs_5_0", D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION, 0, &computeShader, &errorBuff);

    std::vector<D3D12_DESCRIPTOR_RANGE> allRanges;
    std::vector<D3D12_ROOT_PARAMETER> rootParameters;
    ToD3d12RootSignature(bindingLayout, rootParameters, allRanges, m_RootParameterMap, m_BindingLayoutMap);

    D3D12_ROOT_SIGNATURE_DESC computeRootSignatureDesc = {};
    computeRootSignatureDesc.NumParameters = static_cast<UINT>(rootParameters.size());
    computeRootSignatureDesc.pParameters = rootParameters.data();
    computeRootSignatureDesc.NumStaticSamplers = 0;
    computeRootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_DENY_VERTEX_SHADER_ROOT_ACCESS |
        D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
        D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS |
        D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS |
        D3D12_ROOT_SIGNATURE_FLAG_DENY_AMPLIFICATION_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_MESH_SHADER_ROOT_ACCESS;

    ComPtr<ID3DBlob> signature;
    D3D12SerializeRootSignature(&computeRootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, nullptr);
    dx12_check(device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&m_RootSignature)));

    D3D12_COMPUTE_PIPELINE_STATE_DESC computePsoDesc = {};
    computePsoDesc.pRootSignature = m_RootSignature.Get();
    computePsoDesc.CS.pShaderBytecode = computeShader->GetData();
    computePsoDesc.CS.BytecodeLength = computeShader->GetSizeBytes();
    computePsoDesc.NodeMask = 0;
    computePsoDesc.CachedPSO.pCachedBlob = NULL;
    computePsoDesc.CachedPSO.CachedBlobSizeInBytes = 0;
    computePsoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

    dx12_check(device->CreateComputePipelineState(&computePsoDesc, IID_PPV_ARGS(&m_PipelineState)));
}

D3d12PipelineState::~D3d12PipelineState()
{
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


void D3d12CommandList::BeginRenderPass(RenderPassOptions& options)
{
    float clearColor[] = { 0.0f, 0.0f, 0.0f, 1.0f };

    D3D12_CPU_DESCRIPTOR_HANDLE handles[8] = {};

    int numTargets = 0;
    for (int i = 0; i < 8; i++)
    {
        if (options.colorAttachment[i] == nullptr) break;

        D3d12Texture* d3d12Texture = static_cast<D3d12Texture*>(options.colorAttachment[i]);

        if (options.clear)
            m_D3d12CmdList->ClearRenderTargetView(d3d12Texture->GetRtvCpuHandle(), clearColor, 0, nullptr);

        handles[i] = d3d12Texture->GetRtvCpuHandle();
        numTargets++;
    }

    D3d12Texture* d3d12DepthTexture = static_cast<D3d12Texture*>(options.depthAttachment);

    m_D3d12CmdList->OMSetRenderTargets(numTargets, handles, FALSE, d3d12DepthTexture ? &d3d12DepthTexture->GetDsvCpuHandle() : nullptr);

    if (options.depthAttachment)
    {
        m_D3d12CmdList->ClearDepthStencilView(d3d12DepthTexture->GetDsvCpuHandle(), D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
    }

    AlcTextureDesc desc = options.colorAttachment[0]->GetDesc();

    D3D12_VIEWPORT viewport;
    D3D12_RECT scissorRect;
    viewport.TopLeftX = 0;
    viewport.TopLeftY = 0;
    viewport.Width = (FLOAT)desc.width;
    viewport.Height = (FLOAT)desc.height;
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    scissorRect.left = 0;
    scissorRect.top = 0;
    scissorRect.right = desc.width;
    scissorRect.bottom = desc.height;

    m_D3d12CmdList->RSSetViewports(1, &viewport);
    m_D3d12CmdList->RSSetScissorRects(1, &scissorRect);

}

void D3d12CommandList::SetGraphicsPipeline(AlcPipelineState* pipelineState)
{
    D3d12PipelineState* d3d12PipelineState = static_cast<D3d12PipelineState*>(pipelineState);

    assert(d3d12PipelineState);

    m_CurrentPipelineState = d3d12PipelineState;

    m_D3d12CmdList->SetPipelineState(d3d12PipelineState->GetPipelineState());
    m_D3d12CmdList->SetGraphicsRootSignature(d3d12PipelineState->GetRootSignature());
    m_D3d12CmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void D3d12CommandList::SetComputePipeline(AlcPipelineState* pipelineState)
{
    D3d12PipelineState* d3d12PipelineState = static_cast<D3d12PipelineState*>(pipelineState);

    assert(d3d12PipelineState);

    m_CurrentPipelineState = d3d12PipelineState;

    m_D3d12CmdList->SetPipelineState(d3d12PipelineState->GetPipelineState());
    m_D3d12CmdList->SetComputeRootSignature(d3d12PipelineState->GetRootSignature());
}

void D3d12CommandList::BindDynamicBuffer(int slot, size_t sizeInBytes, const void* bufferData)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size());
    assert(m_CurrentPipelineState->m_BindingLayout[slot].access == AlcShaderAccess::Read); //Dynamic buffers can are read-only

    auto heapAllococation = m_UploadBuffer->Allocate(sizeInBytes, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT, m_DeviceRef->GetDevice());
    memcpy(heapAllococation.CPU, bufferData, sizeInBytes);

    m_CBVCache[slot] = heapAllococation.GPU;

    m_DirtyRootParameters |= 1ull << m_CurrentPipelineState->GetRootParameterFromBinding(slot);

    //m_D3d12CmdList->SetGraphicsRootConstantBufferView(slot, heapAllococation.GPU);
}

void D3d12CommandList::BindBuffer(int slot, AlcBuffer* buffer)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size());

    D3d12Buffer* d3d12Buffer = static_cast<D3d12Buffer*>(buffer);

    m_CBVCache[slot] = d3d12Buffer->GPUPtr();

    m_DirtyRootParameters |= 1ull << m_CurrentPipelineState->GetRootParameterFromBinding(slot);
}

void D3d12CommandList::BindTexture(int slot, AlcTexture* texture)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size());

    D3d12Texture* d3d12Texture = static_cast<D3d12Texture*>(texture);

    if (m_CurrentPipelineState->m_BindingLayout[slot].access == AlcShaderAccess::ReadWrite)
        m_DescriptorCache[slot] = d3d12Texture->GetUavCpuHandle();
    else
        m_DescriptorCache[slot] = d3d12Texture->GetSrvCpuHandle();

    m_DirtyRootParameters |= 1ull << m_CurrentPipelineState->GetRootParameterFromBinding(slot);

}

void D3d12CommandList::BindVertexBuffer(AlcBuffer* buffer)
{
    D3d12Buffer* d3d12Buffer = static_cast<D3d12Buffer*>(buffer);

    D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
    vertexBufferView.BufferLocation = d3d12Buffer->GPUPtr();
    vertexBufferView.StrideInBytes = m_CurrentPipelineState->GetVertexStride();
    vertexBufferView.SizeInBytes = (UINT)d3d12Buffer->GetBufferSize();

    m_D3d12CmdList->IASetVertexBuffers(0, 1, &vertexBufferView);
}

void D3d12CommandList::BindIndexBuffer(AlcBuffer* buffer)
{
    D3d12Buffer* d3d12Buffer = static_cast<D3d12Buffer*>(buffer);

    D3D12_INDEX_BUFFER_VIEW indexBufferView;
    indexBufferView.BufferLocation = d3d12Buffer->GPUPtr();
    indexBufferView.Format = DXGI_FORMAT_R32_UINT;
    indexBufferView.SizeInBytes = (UINT)d3d12Buffer->GetBufferSize();

    m_D3d12CmdList->IASetIndexBuffer(&indexBufferView);
}

void D3d12CommandList::Draw(size_t vertexCount)
{
    ApplyDescriptors();
    m_D3d12CmdList->DrawInstanced((UINT)vertexCount, 1, 0, 0);
}

void D3d12CommandList::DrawIndexed(size_t indexCount)
{
    ApplyDescriptors();
    m_D3d12CmdList->DrawIndexedInstanced((UINT)indexCount, 1, 0, 0, 0);
}

void D3d12CommandList::Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ)
{
    ApplyDescriptors(true);
    m_D3d12CmdList->Dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
}

void D3d12CommandList::TransitionResource(AlcTexture* texture, AlcResourceState before, AlcResourceState after)
{
    assert(texture);
    D3d12Texture* d3d12Texture = static_cast<D3d12Texture*>(texture);

    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = d3d12Texture->GetResource();
    barrier.Transition.StateBefore = s_D3d12ResourceStateMap[static_cast<size_t>(before)];
    barrier.Transition.StateAfter = s_D3d12ResourceStateMap[static_cast<size_t>(after)];
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;

    m_D3d12CmdList->ResourceBarrier(1, &barrier);
}

void D3d12CommandList::ApplyDescriptors(bool isCompute)
{
    if (m_DirtyRootParameters == 0)
        return;

    assert(m_DeviceRef);
    assert(m_CurrentPipelineState);

    D3d12RootParameterMappings& rootParameterMap = m_CurrentPipelineState->GetRootParameterMap();

    for (uint32_t iRoot = 0; iRoot < rootParameterMap.size(); iRoot++)
    {
        if ((m_DirtyRootParameters & (1ull << iRoot)) == 0)
            continue;

        D3d12RootParameterMapping& mapping = rootParameterMap[iRoot];

        // Save the top of the descriptor table gpu pointer
        D3D12_GPU_DESCRIPTOR_HANDLE tableGpu = m_DestGpu;

        if (!mapping.isDescriptorTable)
        {
            uint32_t slot = mapping.slotIndex;
            D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = m_CBVCache[slot];

            isCompute ?
                m_D3d12CmdList->SetComputeRootConstantBufferView(iRoot, gpuAddress) :
                m_D3d12CmdList->SetGraphicsRootConstantBufferView(iRoot, gpuAddress);
        }
        else
        {
            for (uint32_t iTable = 0; iTable < mapping.descriptorTable.size(); iTable++)
            {
                uint32_t slot = mapping.descriptorTable[iTable];
                D3D12_CPU_DESCRIPTOR_HANDLE srcCpu = m_DescriptorCache[slot];

                if (!srcCpu.ptr) continue;

                m_DeviceRef->GetDevice()->CopyDescriptorsSimple(1, m_DestCpu, srcCpu, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

                m_DestCpu.ptr += m_DeviceRef->GetCbvSrvUavDescriptorSize();
                m_DestGpu.ptr += m_DeviceRef->GetCbvSrvUavDescriptorSize();
            }

            isCompute ?
                m_D3d12CmdList->SetComputeRootDescriptorTable(iRoot, tableGpu) :
                m_D3d12CmdList->SetGraphicsRootDescriptorTable(iRoot, tableGpu);
        }
    }
    m_DirtyRootParameters = 0;
}

//void D3d12CommandList::ApplyDescriptors(bool isCompute)
//{
//    PIXBeginEvent(PIX_COLOR_DEFAULT, "ApplyDescriptors()");
//    //assert(m_DeviceRef);
//    //assert(m_CurrentPipelineState);
//
//    D3d12RootParameterMappings& rootParameterMap = m_CurrentPipelineState->GetRootParameterMap();
//
//    for (uint32_t iRoot = 0; iRoot < rootParameterMap.size(); iRoot++)
//    {
//        D3d12RootParameterMapping& mapping = rootParameterMap[iRoot];
//
//        // Save the top of the descriptor table gpu pointer
//        D3D12_GPU_DESCRIPTOR_HANDLE tableGpu = m_DestGpu;
//
//        if (!mapping.isDescriptorTable)
//        {
//            uint32_t slot = mapping.slotIndex;
//            D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = m_CBVCache[slot];
//
//            isCompute ?
//                m_D3d12CmdList->SetComputeRootConstantBufferView(iRoot, gpuAddress) :
//                m_D3d12CmdList->SetGraphicsRootConstantBufferView(iRoot, gpuAddress);
//        }
//        else
//        {
//            D3D12_CPU_DESCRIPTOR_HANDLE descriptorTable[32] = {};
//
//            for (uint32_t iTable = 0; iTable < mapping.descriptorTable.size(); iTable++)
//            {
//                uint32_t slot = mapping.descriptorTable[iTable];
//                descriptorTable[iTable] = m_DescriptorCache[slot];
//            }
//
//            auto key = HashTable(descriptorTable);
//
//            auto it = m_TableCache.find(key);
//            if (it != m_TableCache.end())
//            {
//                isCompute ?
//                    m_D3d12CmdList->SetComputeRootDescriptorTable(iRoot, it->second) :
//                    m_D3d12CmdList->SetGraphicsRootDescriptorTable(iRoot, it->second);
//            }
//            else
//            {
//                for (uint32_t iTable = 0; iTable < mapping.descriptorTable.size(); iTable++)
//                {
//                    m_DeviceRef->GetDevice()->CopyDescriptorsSimple(1, m_DestCpu, descriptorTable[iTable], D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
//
//                    m_DestCpu.ptr += m_DeviceRef->GetCbvSrvUavDescriptorSize();
//                    m_DestGpu.ptr += m_DeviceRef->GetCbvSrvUavDescriptorSize();
//                }
//
//                isCompute ?
//                    m_D3d12CmdList->SetComputeRootDescriptorTable(iRoot, tableGpu) :
//                    m_D3d12CmdList->SetGraphicsRootDescriptorTable(iRoot, tableGpu);
//
//                m_TableCache.emplace(key, tableGpu);
//            }
//        }
//    }
//
//    PIXEndEvent();
//}

void D3d12CommandList::CreateDescriptorHeap(ID3D12Device* device)
{
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
    heapDesc.NumDescriptors = 16384;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    heapDesc.NodeMask = 0;
    dx12_check(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_DescriptorHeap)));
}



D3d12GraphicsDevice::D3d12GraphicsDevice()
{
}

D3d12GraphicsDevice::~D3d12GraphicsDevice()
{
    for (int i = 0; i < frameBufferCount; ++i)
    {
        m_Backbuffers[i].reset();
    }

    fence.Reset();
    m_D3d12SwapChain.Reset();
    m_D3d12CommandQueue.Reset();
    m_D3d12Device.Reset();
}


void D3d12GraphicsDevice::Initialize(void* platformWindow)
{
    HWND hWnd = (HWND)platformWindow;
    // Make a DXGI factory
    IDXGIFactory4* dxgiFactory;
    CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&dxgiFactory));

    ID3D12Debug* pdx12Debug = NULL;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&pdx12Debug))))
        pdx12Debug->EnableDebugLayer();

    // Create device
    {
        IDXGIAdapter1* adapter = GetAdapter(dxgiFactory);
        D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_D3d12Device));
    }

    // Create command queue
    {
        D3D12_COMMAND_QUEUE_DESC cqDesc = {};
        cqDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        cqDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT; // direct means the gpu can directly execute this command queue
        m_D3d12Device->CreateCommandQueue(&cqDesc, IID_PPV_ARGS(&m_D3d12CommandQueue));
    }
    {
        D3D12_COMMAND_QUEUE_DESC cqDesc = {};
        cqDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        cqDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        m_D3d12Device->CreateCommandQueue(&cqDesc, IID_PPV_ARGS(&m_D3d12CopyCommandQueue));

        m_D3d12Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_CopyCommandAllocator));
        m_D3d12Device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_CopyCommandAllocator.Get(), NULL, IID_PPV_ARGS(&m_CopyCommandList));
        m_D3d12Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_CopyFence));
        m_CopyEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);

        m_CopyCommandList->Close();
        m_CopyFenceValue = 0;
    }

    dxgiFactory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER);

    g_CbvSrvUavDescriptorSize = m_D3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    g_RtvDescriptorSize = m_D3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    g_DsvDescriptorSize = m_D3d12Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

    // Create swap chain
    {
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.Width = 500;
        swapChainDesc.Height = 500;
        swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        swapChainDesc.Stereo = FALSE;
        swapChainDesc.SampleDesc = { 1, 0 };
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.BufferCount = frameBufferCount;
        swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
        swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

        ComPtr<IDXGISwapChain1> swapChain1;
        dxgiFactory->CreateSwapChainForHwnd(m_D3d12CommandQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
        swapChain1.As(&m_D3d12SwapChain);

        dxgiFactory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER);

        // Get the current back buffer (can be 0,1,2 but most likely 0)
        m_FrameIndex = m_D3d12SwapChain->GetCurrentBackBufferIndex();

        CreateBackbuffers();
    }

    m_D3d12Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));

    m_FenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);

    for (int i = 0; i < frameBufferCount; i++)
    {
        m_FenceValues[i] = 0;
    }
}

void D3d12GraphicsDevice::CreateBackbuffers()
{
    DXGI_SWAP_CHAIN_DESC1 scDesc{};
    m_D3d12SwapChain->GetDesc1(&scDesc);

    AlcTextureDesc backDesc{};
    backDesc.type = AlcTextureDesc::TextureType2D;
    backDesc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM;      // MUST match swapchain format
    backDesc.width = scDesc.Width;
    backDesc.height = scDesc.Height;
    backDesc.depth = 1;
    backDesc.arraySize = 1;
    backDesc.sampleCount = scDesc.SampleDesc.Count;
    backDesc.mipmapLevelCount = 1;
    backDesc.usage = RenderTarget;
    backDesc.access = Private;

    for (UINT i = 0; i < frameBufferCount; ++i)
    {
        ComPtr<ID3D12Resource> buffer;
        HRESULT hr = m_D3d12SwapChain->GetBuffer(i, IID_PPV_ARGS(&buffer));
        assert(SUCCEEDED(hr));

        m_Backbuffers[i] = std::unique_ptr<AlcTexture>(CreateTextureFromSwapchain(buffer.Get(), backDesc, D3D12_RESOURCE_STATE_PRESENT));
    }
}

int D3d12GraphicsDevice::BeginFrame()
{
    // Wait for previous frame
    m_FrameIndex = m_D3d12SwapChain->GetCurrentBackBufferIndex();

    if (fence->GetCompletedValue() < m_FenceValues[m_FrameIndex])
    {
        fence->SetEventOnCompletion(m_FenceValues[m_FrameIndex], m_FenceEvent);
        WaitForSingleObject(m_FenceEvent, INFINITE);
    }

    m_FenceValues[m_FrameIndex] = ++m_CurrentFenceValue;

    return m_FrameIndex;
}

void D3d12GraphicsDevice::SubmitFrame(AlcCommandBuffer** commandLists, size_t count)
{
    std::vector<ID3D12CommandList*> nativeLists;
    nativeLists.reserve(count);

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        for (int i = 0; i < count; i++)
        {
            D3d12CommandList* pooled = static_cast<D3d12CommandList*>(commandLists[i]);

            // Should be Recording right now
            pooled->m_D3d12CmdList->Close();
            nativeLists.push_back(pooled->m_D3d12CmdList.Get());

            pooled->state = CmdListState::InFlight;
            pooled->lastFenceValue = m_CurrentFenceValue;
        }
    }

    m_D3d12CommandQueue->ExecuteCommandLists((UINT)count, nativeLists.data());

    m_D3d12CommandQueue->Signal(fence.Get(), m_CurrentFenceValue);

    m_D3d12SwapChain->Present(0, DXGI_PRESENT_ALLOW_TEARING);
}

AlcCommandBuffer* D3d12GraphicsDevice::BeginCommandList()
{
    std::lock_guard<std::mutex> lock(m_mutex);

    const UINT64 completedFence = fence->GetCompletedValue();

    // First pass: move any finished InFlight lists back to Available.
    for (auto& entry : m_pool)
    {
        if (entry->state == CmdListState::InFlight &&
            entry->lastFenceValue <= completedFence)
        {
            entry->state = CmdListState::Available;
        }
    }

    // Second pass: find an Available entry.
    D3d12CommandList* chosen = nullptr;
    for (auto& entry : m_pool)
    {
        if (entry->state == CmdListState::Available)
        {
            chosen = entry.get();
            break;
        }
    }

    if (!chosen)
    {
        std::unique_ptr<D3d12CommandList> newEntry = std::make_unique<D3d12CommandList>();

        dx12_check(m_D3d12Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&newEntry->m_D3d12CmdAllocator)));

        dx12_check(m_D3d12Device->CreateCommandList(
            0,                  // single GPU
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            newEntry->m_D3d12CmdAllocator.Get(),
            nullptr,            // initial PSO (optional)
            IID_PPV_ARGS(&newEntry->m_D3d12CmdList)
        ));

        // Newly created command lists start in "open" state in D3D12,
        // but our flow assumes Reset() before use, so we close it once.
        newEntry->m_D3d12CmdList->Close();

        newEntry->CreateDescriptorHeap(m_D3d12Device.Get());
        newEntry->m_UploadBuffer = std::make_unique<DXUploadBuffer>();

        newEntry->state = CmdListState::Available;
        newEntry->lastFenceValue = 0;

        m_pool.push_back(std::move(newEntry));
        chosen = m_pool.back().get();
    }

    chosen->m_D3d12CmdAllocator->Reset();
    chosen->m_D3d12CmdList->Reset(chosen->m_D3d12CmdAllocator.Get(), nullptr);
    chosen->state = CmdListState::Recording;

   
    {
        chosen->m_DeviceRef = this;
        chosen->m_DestCpu = chosen->m_DescriptorHeap->GetCPUDescriptorHandleForHeapStart();
        chosen->m_DestGpu = chosen->m_DescriptorHeap->GetGPUDescriptorHandleForHeapStart();
        chosen->m_DirtyRootParameters = 0ull;
    
        chosen->m_UploadBuffer->Reset();

        ID3D12DescriptorHeap* heaps[] = { chosen->m_DescriptorHeap.Get() };
        chosen->m_D3d12CmdList->SetDescriptorHeaps(1, heaps);
    }

    return chosen;
}

AlcPipelineState* D3d12GraphicsDevice::CreateGraphicsPipelineState(const AlcGraphicsPipelineDesc& desc)
{
    D3d12PipelineState* pipelineState = new D3d12PipelineState(desc, m_D3d12Device.Get());
    return pipelineState;
}

AlcPipelineState* D3d12GraphicsDevice::CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader)
{
    D3d12PipelineState* pipelineState = new D3d12PipelineState(bindingLayout, computeShader, m_D3d12Device.Get());
    return pipelineState;
}

AlcTexture* D3d12GraphicsDevice::CreateTexture(const AlcTextureDesc& desc)
{
    D3d12Texture* texture = new D3d12Texture(desc, m_D3d12Device.Get());
    return texture;
}

AlcTexture* D3d12GraphicsDevice::CreateTextureFromSwapchain(ID3D12Resource* existingResource, const AlcTextureDesc& desc, D3D12_RESOURCE_STATES initialState)
{
    D3d12Texture* texture = new D3d12Texture(existingResource, desc, initialState, m_D3d12Device.Get());
    return texture;
}

AlcBuffer* D3d12GraphicsDevice::CreateBuffer(const AlcBufferDesc& desc)
{
    D3d12Buffer* buffer = new D3d12Buffer(desc, m_D3d12Device.Get());
    return buffer;
}

void D3d12GraphicsDevice::Resize(uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0)
        return;

    if (m_Width != width || m_Height != height)
    {
        m_Width = width;
        m_Height = height;

        WaitIdle();

        for (int i = 0; i < frameBufferCount; ++i)
        {
            m_Backbuffers[i].reset();
            m_FenceValues[i] = m_FenceValues[m_FrameIndex];
        }

        DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
        m_D3d12SwapChain->GetDesc(&swapChainDesc);
        dx12_check(m_D3d12SwapChain->ResizeBuffers(frameBufferCount, m_Width, m_Height, swapChainDesc.BufferDesc.Format, swapChainDesc.Flags));

        m_FrameIndex = m_D3d12SwapChain->GetCurrentBackBufferIndex();

        CreateBackbuffers();
    }
}

void D3d12GraphicsDevice::WaitIdle()
{
    uint64_t fenceValueForSignal = ++m_CurrentFenceValue;
    m_D3d12CommandQueue->Signal(fence.Get(), fenceValueForSignal);
    if (fence->GetCompletedValue() < fenceValueForSignal)
    {
        fence->SetEventOnCompletion(fenceValueForSignal, m_FenceEvent);
        WaitForSingleObject(m_FenceEvent, INFINITE);
    }
}

void D3d12GraphicsDevice::CopyToTexture(AlcTexture* dest, AlcTextureData* data, uint32_t numSubresources)
{
    D3d12Texture* d3d12Texture = static_cast<D3d12Texture*>(dest);
    AlcTextureDesc desc = dest->GetDesc();

    ComPtr<ID3D12Resource> textureUpload;

    D3D12_RESOURCE_DESC textureDesc = d3d12Texture->GetResource()->GetDesc();

    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts(numSubresources);
    std::vector<UINT64> rowSizesInBytes(numSubresources);
    std::vector<UINT> rowCounts(numSubresources);
    UINT64 totalBytes = 0;
    m_D3d12Device->GetCopyableFootprints(&textureDesc, 0, numSubresources, 0, layouts.data(), rowCounts.data(), rowSizesInBytes.data(), &totalBytes);

    dx12_check(m_D3d12Device->CreateCommittedResource(
        &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD),
        D3D12_HEAP_FLAG_NONE,
        &CD3DX12_RESOURCE_DESC::Buffer(totalBytes),
        D3D12_RESOURCE_STATE_GENERIC_READ,
        nullptr,
        IID_PPV_ARGS(&textureUpload)
    ));


    std::vector<D3D12_SUBRESOURCE_DATA> textureData(numSubresources);
    for (int i = 0; i < layouts.size(); i++)
    {
        AlcTextureData& subresource = data[i];
        textureData[i].pData = subresource.pData;
        textureData[i].RowPitch = subresource.rowPitch;
        textureData[i].SlicePitch = subresource.slicePitch;
    }


    m_CopyCommandAllocator->Reset();
    m_CopyCommandList->Reset(m_CopyCommandAllocator.Get(), nullptr);

    m_CopyCommandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(d3d12Texture->GetResource(), D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COPY_DEST));

    UpdateSubresources(m_CopyCommandList.Get(), d3d12Texture->GetResource(), textureUpload.Get(), 0, 0, numSubresources, textureData.data());

    m_CopyCommandList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(d3d12Texture->GetResource(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE));

    m_CopyCommandList->Close();
    m_D3d12CopyCommandQueue->ExecuteCommandLists(1, reinterpret_cast<ID3D12CommandList**>(m_CopyCommandList.GetAddressOf()));
    m_D3d12CopyCommandQueue->Signal(m_CopyFence.Get(), ++m_CopyFenceValue);
    m_CopyFence->SetEventOnCompletion(m_CopyFenceValue, m_CopyEvent);
    WaitForSingleObject(m_CopyEvent, INFINITE);
}

AlcTexture* D3d12GraphicsDevice::GetCurrentBackbuffer()
{
    return m_Backbuffers[m_FrameIndex].get();
}

AlcGraphicsDevice* MakeGraphicsDevice()
{
    return new D3d12GraphicsDevice;
}
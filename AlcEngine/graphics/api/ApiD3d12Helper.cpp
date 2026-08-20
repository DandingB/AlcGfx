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



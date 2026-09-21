#pragma once
#include "../GfxApiBase.h"
#include "d3dx12.h"

#include <stdint.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include <mutex>
#include <vector>
#include <deque>
#include <unordered_map>
#include <cassert>
#include <map>
#include <algorithm>
#include <functional>
#include <cstdint>
#include <set>
#include <queue>

using Microsoft::WRL::ComPtr;

#define _KB(x) (x * 1024)
#define _MB(x) (x * 1024 * 1024)

#define _64KB _KB(64)
#define _1MB _MB(1)
#define _2MB _MB(2)
#define _4MB _MB(4)
#define _8MB _MB(8)
#define _16MB _MB(16)
#define _32MB _MB(32)
#define _64MB _MB(64)
#define _128MB _MB(128)
#define _256MB _MB(256)


//#define dx12_assert(cond, fname) { wilog_assert(cond, "DX12 error: %s failed with %s (%s:%d)", fname, wi::helper::GetPlatformErrorString(hr).c_str(), relative_path(__FILE__), __LINE__); }
//#define dx12_check(call) [&]() { dx12_assert(SUCCEEDED(call), extract_function_name(#call).c_str()); return hr; }()

#define dx12_check(call) { if(!SUCCEEDED(call)) { __debugbreak(); } }


AlcPixelFormat ToAlcPixelFormat(DXGI_FORMAT format);


struct D3d12RootParameterMapping
{
    bool isDescriptorTable;

    // If descriptor table, fill with the slot index that corresponds to this descriptor
    std::vector<uint32_t> descriptorTable;

    // If not descriptor table, fill with the slot index that corresponds to root parameter
    uint32_t slotIndex;
};

typedef std::vector<D3d12RootParameterMapping> D3d12RootParameterMappings;
typedef std::vector<uint32_t>                  D3d12BindingLayoutMappings;


IDXGIAdapter1* GetAdapter(IDXGIFactory4* dxgiFactory);

void ConvertPixelFormat(
    AlcPixelFormat fmt,
    DXGI_FORMAT& outResourceFormat,
    DXGI_FORMAT& outSrvFormat,
    DXGI_FORMAT& outRtvFormat,
    DXGI_FORMAT& outDsvFormat,
    DXGI_FORMAT& outUavFormat
);

D3D12_HEAP_TYPE ConvertHeapType(AlcCpuAccess access);

D3D12_RESOURCE_FLAGS CalcResourceFlags(const AlcTextureDesc& inDesc);

D3D12_RESOURCE_STATES CalcInitialState(const AlcTextureDesc& inDesc, bool hasUav, bool hasRtv, bool hasDsv, D3D12_HEAP_TYPE heapType);

void FillSrvDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_SHADER_RESOURCE_VIEW_DESC& outSrvDesc);
void FillUavDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_UNORDERED_ACCESS_VIEW_DESC& outUavDesc);
void FillRtvDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_RENDER_TARGET_VIEW_DESC& outRtvDesc);
void FillDsvDesc(const AlcTextureViewDesc& viewDesc, const AlcTextureDesc& texDesc, D3D12_DEPTH_STENCIL_VIEW_DESC& outDsvDesc);

D3D12_SHADER_VISIBILITY MapVisibility(AlcShaderStage stages);

void ToD3d12RootSignature(const AlcBindingLayout& bindingLayout, std::vector<D3D12_ROOT_PARAMETER>& outRootParameters, std::vector<D3D12_DESCRIPTOR_RANGE>& outRanges,
    D3d12RootParameterMappings& outParameterMappings, D3d12BindingLayoutMappings& outBindingLayoutMappings);


void ToD3d12StaticSampler(const AlcSampler& samplerDesc, D3D12_STATIC_SAMPLER_DESC& d3d12SamplerDesc, uint32_t shaderRegister);



class DXDescriptorAllocatorPage;

class DXDescriptorAllocation
{
public:
    // Creates a NULL descriptor.
    DXDescriptorAllocation();

    DXDescriptorAllocation(D3D12_CPU_DESCRIPTOR_HANDLE descriptor, uint32_t numHandles, uint32_t descriptorSize, std::shared_ptr<DXDescriptorAllocatorPage> page);

    // The destructor will automatically free the allocation.
    ~DXDescriptorAllocation();

    // Copies are not allowed.
    DXDescriptorAllocation(const DXDescriptorAllocation&) = delete;
    DXDescriptorAllocation& operator=(const DXDescriptorAllocation&) = delete;

    // Move is allowed.
    DXDescriptorAllocation(DXDescriptorAllocation&& allocation);
    DXDescriptorAllocation& operator=(DXDescriptorAllocation&& other);

    // Check if this a valid descriptor.
    bool IsNull() const;

    // Get a descriptor at a particular offset in the allocation.
    D3D12_CPU_DESCRIPTOR_HANDLE GetDescriptorHandle(uint32_t offset = 0) const;

    // Get the number of (consecutive) handles for this allocation.
    uint32_t GetNumHandles() const;

    // Get the heap that this allocation came from.
    // (For internal use only).
    std::shared_ptr<DXDescriptorAllocatorPage> GetDescriptorAllocatorPage() const;

private:
    // Free the descriptor back to the heap it came from.
    void Free();

    // The base descriptor.
    D3D12_CPU_DESCRIPTOR_HANDLE m_Descriptor;
    // The number of descriptors in this allocation.
    uint32_t m_NumHandles;
    // The offset to the next descriptor.
    uint32_t m_DescriptorSize;

    // A pointer back to the original page where this allocation came from.
    std::shared_ptr<DXDescriptorAllocatorPage> m_Page;
};


class DXDescriptorAllocator
{
public:
    DXDescriptorAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type, ID3D12Device* device, uint32_t numDescriptorsPerHeap = 256);
    virtual ~DXDescriptorAllocator();

    /**
     * Allocate a number of contiguous descriptors from a CPU visible descriptor heap.
     *
     * @param numDescriptors The number of contiguous descriptors to allocate.
     * Cannot be more than the number of descriptors per descriptor heap.
     */
    DXDescriptorAllocation Allocate(uint32_t numDescriptors = 1);

    /**
     * When the frame has completed, the stale descriptors can be released.
     */
    void ReleaseStaleDescriptors(uint64_t frameNumber);

private:
    using DescriptorHeapPool = std::vector< std::shared_ptr<DXDescriptorAllocatorPage> >;

    // Create a new heap with a specific number of descriptors.
    std::shared_ptr<DXDescriptorAllocatorPage> CreateAllocatorPage();

    D3D12_DESCRIPTOR_HEAP_TYPE m_HeapType;
    uint32_t m_NumDescriptorsPerHeap;

    DescriptorHeapPool m_HeapPool;
    // Indices of available heaps in the heap pool.
    std::set<size_t> m_AvailableHeaps;

    std::mutex m_AllocationMutex;

	ID3D12Device* m_DeviceRef;
};



class DXDescriptorAllocatorPage : public std::enable_shared_from_this<DXDescriptorAllocatorPage>
{
public:
    DXDescriptorAllocatorPage(D3D12_DESCRIPTOR_HEAP_TYPE type, uint32_t numDescriptors, ID3D12Device* device);

    D3D12_DESCRIPTOR_HEAP_TYPE GetHeapType() const;

    /**
    * Check to see if this descriptor page has a contiguous block of descriptors
    * large enough to satisfy the request.
    */
    bool HasSpace(uint32_t numDescriptors) const;

    /**
    * Get the number of available handles in the heap.
    */
    uint32_t NumFreeHandles() const;

    /**
    * Allocate a number of descriptors from this descriptor heap.
    * If the allocation cannot be satisfied, then a NULL descriptor
    * is returned.
    */
    DXDescriptorAllocation Allocate(uint32_t numDescriptors);

    /**
    * Return a descriptor back to the heap.
    * @param frameNumber Stale descriptors are not freed directly, but put
    * on a stale allocations queue. Stale allocations are returned to the heap
    * using the DXDescriptorAllocatorPage::ReleaseStaleAllocations method.
    */
    void Free(DXDescriptorAllocation&& descriptorHandle, uint64_t frameNumber);

    /**
    * Returned the stale descriptors back to the descriptor heap.
    */
    void ReleaseStaleDescriptors(uint64_t frameNumber);

protected:

    // Compute the offset of the descriptor handle from the start of the heap.
    uint32_t ComputeOffset(D3D12_CPU_DESCRIPTOR_HANDLE handle);

    // Adds a new block to the free list.
    void AddNewBlock(uint32_t offset, uint32_t numDescriptors);

    // Free a block of descriptors.
    // This will also merge free blocks in the free list to form larger blocks
    // that can be reused.
    void FreeBlock(uint32_t offset, uint32_t numDescriptors);

private:
    // The offset (in descriptors) within the descriptor heap.
    using OffsetType = uint32_t;
    // The number of descriptors that are available.
    using SizeType = uint32_t;

    struct FreeBlockInfo;
    // A map that lists the free blocks by the offset within the descriptor heap.
    using FreeListByOffset = std::map<OffsetType, FreeBlockInfo>;

    // A map that lists the free blocks by size.
    // Needs to be a multimap since multiple blocks can have the same size.
    using FreeListBySize = std::multimap<SizeType, FreeListByOffset::iterator>;

    struct FreeBlockInfo
    {
        FreeBlockInfo(SizeType size)
            : Size(size)
        {
        }

        SizeType Size;
        FreeListBySize::iterator FreeListBySizeIt;
    };

    struct StaleDescriptorInfo
    {
        StaleDescriptorInfo(OffsetType offset, SizeType size, uint64_t frame)
            : Offset(offset)
            , Size(size)
            , FrameNumber(frame)
        {
        }

        // The offset within the descriptor heap.
        OffsetType Offset;
        // The number of descriptors
        SizeType Size;
        // The frame number that the descriptor was freed.
        uint64_t FrameNumber;
    };

    // Stale descriptors are queued for release until the frame that they were freed
    // has completed.
    using StaleDescriptorQueue = std::queue<StaleDescriptorInfo>;

    FreeListByOffset m_FreeListByOffset;
    FreeListBySize m_FreeListBySize;
    StaleDescriptorQueue m_StaleDescriptors;

    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> m_d3d12DescriptorHeap;
    D3D12_DESCRIPTOR_HEAP_TYPE m_HeapType;
    CD3DX12_CPU_DESCRIPTOR_HANDLE m_BaseDescriptor;
    uint32_t m_DescriptorHandleIncrementSize;
    uint32_t m_NumDescriptorsInHeap;
    uint32_t m_NumFreeHandles;

    std::mutex m_AllocationMutex;
};




class DXUploadBuffer
{
public:
    struct Allocation
    {
        void* CPU;
        D3D12_GPU_VIRTUAL_ADDRESS GPU;
    };
    explicit DXUploadBuffer(size_t pageSize = _2MB);

    virtual ~DXUploadBuffer();

    size_t GetPageSize() const { return m_PageSize; }
    Allocation Allocate(size_t sizeInBytes, size_t alignment, ID3D12Device* device);
    void Reset();

private:
    struct Page
    {
        Page(size_t sizeInBytes, ID3D12Device* device);
        ~Page();

        bool HasSpace(size_t sizeInBytes, size_t alignment) const;
        Allocation Allocate(size_t sizeInBytes, size_t alignment);
        void Reset();

    private:
        Microsoft::WRL::ComPtr<ID3D12Resource> m_d3d12Resource;
        void* m_CPUPtr;
        D3D12_GPU_VIRTUAL_ADDRESS m_GPUPtr;
        size_t m_PageSize;
        size_t m_Offset;
    };

    using PagePool = std::deque< std::shared_ptr<Page> >;

    std::shared_ptr<Page> RequestPage(ID3D12Device* device);

    PagePool m_PagePool;
    PagePool m_AvailablePages;
    std::shared_ptr<Page> m_CurrentPage;
    size_t m_PageSize;
};

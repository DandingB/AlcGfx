#pragma once
#include "../GfxApiBase.h"

#include <stdint.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#include <mutex>
#include <vector>
#include <deque>
#include <unordered_map>
#include <cassert>

using Microsoft::WRL::ComPtr;

static const int frameBufferCount = 3;

class D3d12GraphicsDevice;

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

class D3d12Buffer : public AlcBuffer
{
public:
    D3d12Buffer(const AlcBufferDesc& desc, ID3D12Device* device);
    ~D3d12Buffer();

    void* Data() override { return m_CPUPtr; }
    D3D12_GPU_VIRTUAL_ADDRESS GPUPtr() { return m_GPUPtr; }

private:
    ComPtr<ID3D12Resource> m_Resource;

    D3D12_GPU_VIRTUAL_ADDRESS m_GPUPtr;
    void* m_CPUPtr;

};

class D3d12Texture : public AlcTexture
{
public:
    D3d12Texture(const AlcTextureDesc& desc, ID3D12Device* device);
    D3d12Texture(ID3D12Resource* existingResource, const AlcTextureDesc& desc, D3D12_RESOURCE_STATES initialState, ID3D12Device* device);
    ~D3d12Texture();

    // --- Getters ---

    ID3D12Resource* GetResource()     const { return m_resource.Get(); }
    D3D12_RESOURCE_STATES     GetCurrentState() const { return m_currentState; }

    // SRV/UAV heap
    ID3D12DescriptorHeap* GetSrvUavHeap()   const { return m_srvUavHeap.Get(); }

    bool                      HasSrv()         const { return m_srvCpu.ptr != 0; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetSrvCpuHandle() const { return m_srvCpu; }
    //D3D12_GPU_DESCRIPTOR_HANDLE GetSrvGpuHandle() const { return m_srvGpu; }

    bool                      HasUav()         const { return m_uavCpu.ptr != 0; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetUavCpuHandle() const { return m_uavCpu; }
    //D3D12_GPU_DESCRIPTOR_HANDLE GetUavGpuHandle() const { return m_uavGpu; }

    bool                      HasRtv()         const { return m_rtvCpu.ptr != 0; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetRtvCpuHandle() const { return m_rtvCpu; }
    ID3D12DescriptorHeap* GetRtvHeap()     const { return m_rtvHeap.Get(); }

    bool                      HasDsv()         const { return m_dsvCpu.ptr != 0; }
    D3D12_CPU_DESCRIPTOR_HANDLE GetDsvCpuHandle() const { return m_dsvCpu; }
    ID3D12DescriptorHeap* GetDsvHeap()     const { return m_dsvHeap.Get(); }


private:
    ComPtr<ID3D12Resource>   m_resource;
    D3D12_RESOURCE_STATES    m_currentState{ D3D12_RESOURCE_STATE_COMMON };

    DXGI_FORMAT              m_resourceFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_srvFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_rtvFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_dsvFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_uavFormat{ DXGI_FORMAT_UNKNOWN };

    // SRV/UAV heap
    ComPtr<ID3D12DescriptorHeap> m_srvUavHeap;
    D3D12_CPU_DESCRIPTOR_HANDLE  m_srvCpu{};
    //D3D12_GPU_DESCRIPTOR_HANDLE  m_srvGpu{};
    D3D12_CPU_DESCRIPTOR_HANDLE  m_uavCpu{};
    //D3D12_GPU_DESCRIPTOR_HANDLE  m_uavGpu{};

    // RTV heap (CPU-only)
    ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
    D3D12_CPU_DESCRIPTOR_HANDLE  m_rtvCpu{};

    // DSV heap (CPU-only)
    ComPtr<ID3D12DescriptorHeap> m_dsvHeap;
    D3D12_CPU_DESCRIPTOR_HANDLE  m_dsvCpu{};

};



class D3d12PipelineState : public AlcPipelineState
{
public:
    D3d12PipelineState(const AlcGraphicsPipelineDesc& desc, ID3D12Device* device);
    D3d12PipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, ID3D12Device* device);
    ~D3d12PipelineState();

    inline ID3D12RootSignature* GetRootSignature() const { return m_RootSignature.Get(); }
    inline ID3D12PipelineState* GetPipelineState() const { return m_PipelineState.Get(); }
    inline D3d12RootParameterMappings GetRootParameterMap() { return m_RootParameterMap; }  
    inline uint32_t GetVertexStride() { return m_VertexStride; }

    inline uint32_t GetRootParameterFromBinding(uint32_t slot) { return m_BindingLayoutMap[slot]; }

private:
    ComPtr<ID3D12RootSignature> m_RootSignature;
    ComPtr<ID3D12PipelineState> m_PipelineState;

    D3d12RootParameterMappings m_RootParameterMap;
    D3d12BindingLayoutMappings m_BindingLayoutMap;

    uint32_t m_VertexStride;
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


enum class CmdListState
{
    Available,  // can be reused immediately
    Recording,  // returned by BeginCommandList, user is recording into it
    InFlight    // submitted to GPU, cannot be reset yet
};

class D3d12CommandList : public AlcCommandBuffer
{
public:
    void BeginRenderPass(RenderPassOptions& options) override;
    void SetGraphicsPipeline(AlcPipelineState* pipelineState) override;
    void SetComputePipeline(AlcPipelineState* pipelineState) override;
    void BindDynamicBuffer(int slot, size_t sizeInBytes, const void* bufferData) override;
    void BindBuffer(int slot, AlcBuffer* buffer) override;
    void BindTexture(int slot, AlcTexture* texture);
    void BindVertexBuffer(AlcBuffer* buffer) override;
    void BindIndexBuffer(AlcBuffer* buffer) override;
    void Draw(size_t vertexCount) override;
    void DrawIndexed(size_t indexCount) override;
    void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ) override;
    void TransitionResource(AlcTexture* texture, AlcResourceState before, AlcResourceState after) override;

    void ApplyDescriptors(bool compute = false);
    void CreateDescriptorHeap(ID3D12Device* device);

public:
    ComPtr<ID3D12CommandAllocator>      m_D3d12CmdAllocator;
    ComPtr<ID3D12GraphicsCommandList>   m_D3d12CmdList;

    UINT64 lastFenceValue = 0;
    CmdListState state = CmdListState::Available;

    D3D12_GPU_VIRTUAL_ADDRESS    m_CBVCache[32];

    ComPtr<ID3D12DescriptorHeap> m_DescriptorHeap;
    D3D12_CPU_DESCRIPTOR_HANDLE  m_DescriptorCache[32];
    D3D12_CPU_DESCRIPTOR_HANDLE  m_DestCpu;
    D3D12_GPU_DESCRIPTOR_HANDLE  m_DestGpu;

    uint64_t m_DirtyRootParameters;

    //using TableKey = uint64_t;
    //std::unordered_map<TableKey, D3D12_GPU_DESCRIPTOR_HANDLE> m_TableCache;


    std::unique_ptr<DXUploadBuffer> m_UploadBuffer;

    D3d12PipelineState* m_CurrentPipelineState;
    D3d12GraphicsDevice* m_DeviceRef;
};



class D3d12GraphicsDevice : public AlcGraphicsDevice
{
public:
    D3d12GraphicsDevice();
    ~D3d12GraphicsDevice();

    void Initialize(void* platformWindow) override;
    int  BeginFrame() override;
    void SubmitFrame(AlcCommandBuffer** commandLists, size_t count) override;
    void Resize(uint32_t width, uint32_t height) override;
    void WaitIdle() override;

    AlcCommandBuffer* BeginCommandList() override;
    AlcPipelineState* CreateGraphicsPipelineState(const AlcGraphicsPipelineDesc& desc) override;
    AlcPipelineState* CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader) override;
    AlcTexture* CreateTexture(const AlcTextureDesc& desc) override;
    AlcTexture* CreateTextureFromSwapchain(ID3D12Resource* existingResource, const AlcTextureDesc& desc, D3D12_RESOURCE_STATES initialState);
    AlcBuffer* CreateBuffer(const AlcBufferDesc& desc) override;

    void CopyToTexture(AlcTexture* dest, AlcTextureData* data, uint32_t numSubresources) override;

    AlcTexture* GetCurrentBackbuffer() override;

    ID3D12Device5* GetDevice() { return m_D3d12Device.Get(); }
    inline uint32_t GetCbvSrvUavDescriptorSize() { return g_CbvSrvUavDescriptorSize; }

private:
    void CreateBackbuffers();

private:
    ComPtr<ID3D12Device5>		m_D3d12Device;
    ComPtr<ID3D12CommandQueue>	m_D3d12CommandQueue;
    ComPtr<IDXGISwapChain4>		m_D3d12SwapChain;

    ComPtr<IDXGIFactory4>		m_dxgiFactory;

    ComPtr<ID3D12Fence> fence;
    HANDLE m_FenceEvent;
    UINT64 m_CurrentFenceValue = 0;
    UINT64 m_FenceValues[frameBufferCount];

    std::unique_ptr<AlcTexture> m_Backbuffers[frameBufferCount];

    uint8_t m_FrameIndex;

    std::mutex m_mutex;
    std::vector<std::unique_ptr<D3d12CommandList>> m_pool;

    ComPtr<ID3D12CommandQueue>	m_D3d12CopyCommandQueue;
    ComPtr<ID3D12CommandAllocator> m_CopyCommandAllocator;
    ComPtr<ID3D12GraphicsCommandList> m_CopyCommandList;
    ComPtr<ID3D12Fence> m_CopyFence;
    HANDLE m_CopyEvent;
    UINT64 m_CopyFenceValue;

    uint32_t m_Width;
    uint32_t m_Height;

    uint32_t g_CbvSrvUavDescriptorSize;
    uint32_t g_RtvDescriptorSize;
    uint32_t g_DsvDescriptorSize;
};

//
//inline D3d12CommandList::TableKey HashTable(D3D12_CPU_DESCRIPTOR_HANDLE* slots)
//{
//    uint64_t h = 1469598103934665603ull; // FNV-1a
//    for (int i = 0; i < 32; i++) 
//    {
//        uint64_t v = (uint64_t)slots[i].ptr;
//        h ^= v; h *= 1099511628211ull;
//    }
//    return h;
//}

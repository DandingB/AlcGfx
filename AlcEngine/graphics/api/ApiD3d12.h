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

#include "ApiD3d12helper.h"

using Microsoft::WRL::ComPtr;

static const int frameBufferCount = 3;

class D3d12GraphicsDevice;
class D3d12Texture;


class D3d12Buffer : public AlcBuffer
{
public:
    D3d12Buffer(const AlcBufferDesc& desc, ID3D12Device* device);
    ~D3d12Buffer();

    void* Data() override { return m_CPUPtr; }
    D3D12_GPU_VIRTUAL_ADDRESS GPUPtr() { return m_GPUPtr; }

private:
    ComPtr<ID3D12Resource>     m_Resource;
    D3D12_GPU_VIRTUAL_ADDRESS  m_GPUPtr;
    void*                      m_CPUPtr;

};


class D3d12TextureView : public AlcTextureView
{
public:
    D3d12TextureView(const AlcTextureViewDesc& desc, D3d12Texture* texture, D3d12GraphicsDevice* device);
    ~D3d12TextureView();

    bool                        HasSrv()         const { return !m_SrvAllocation.IsNull(); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetSrvCpuHandle() const { return m_SrvAllocation.GetDescriptorHandle(); }

    bool                        HasUav()         const { return !m_UavAllocation.IsNull(); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetUavCpuHandle() const { return m_UavAllocation.GetDescriptorHandle(); }

    bool                        HasRtv()         const { return !m_RtvAllocation.IsNull(); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetRtvCpuHandle() const { return m_RtvAllocation.GetDescriptorHandle(); }

    bool                        HasDsv()         const { return !m_DsvAllocation.IsNull(); }
    D3D12_CPU_DESCRIPTOR_HANDLE GetDsvCpuHandle() const { return m_DsvAllocation.GetDescriptorHandle(); }

private:
    DXDescriptorAllocation	 m_SrvAllocation;
    DXDescriptorAllocation	 m_UavAllocation;
    DXDescriptorAllocation	 m_RtvAllocation;
    DXDescriptorAllocation	 m_DsvAllocation;

    DXGI_FORMAT              m_SrvFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_UavFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_RtvFormat{ DXGI_FORMAT_UNKNOWN };
    DXGI_FORMAT              m_DsvFormat{ DXGI_FORMAT_UNKNOWN };
};


class D3d12Texture : public AlcTexture
{
public:
    D3d12Texture(const AlcTextureDesc& desc, D3d12GraphicsDevice* device);
    D3d12Texture(ID3D12Resource* existingResource, const AlcTextureDesc& desc, D3D12_RESOURCE_STATES initialState, D3d12GraphicsDevice* device);
    ~D3d12Texture();

    ID3D12Resource*         GetResource()     const { return m_Resource.Get(); }
    D3D12_RESOURCE_STATES   GetCurrentState() const { return m_CurrentState; }

private:
    ComPtr<ID3D12Resource>   m_Resource;
    DXGI_FORMAT              m_ResourceFormat   { DXGI_FORMAT_UNKNOWN };
    D3D12_RESOURCE_STATES    m_CurrentState     { D3D12_RESOURCE_STATE_COMMON };
};


class D3d12PipelineState : public AlcPipelineState
{
public:
    D3d12PipelineState(const AlcGraphicsPipelineDesc& desc, ID3D12Device* device);
    D3d12PipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, ID3D12Device* device);
    ~D3d12PipelineState();

    inline ID3D12RootSignature* GetRootSignature() const { return m_RootSignature.Get(); }
    inline ID3D12PipelineState* GetPipelineState() const { return m_PipelineState.Get(); }
    inline D3d12RootParameterMappings& GetRootParameterMap() { return m_RootParameterMap; }  
    inline D3d12BindingLayoutMappings& GetBindingLayoutMap() { return m_BindingLayoutMap; }
    inline uint32_t GetVertexStride() { return m_VertexStride; }

    inline uint32_t GetRootParameterFromBinding(uint32_t slot) { return m_BindingLayoutMap[slot]; }

private:
    ComPtr<ID3D12RootSignature> m_RootSignature;
    ComPtr<ID3D12PipelineState> m_PipelineState;

    D3d12RootParameterMappings m_RootParameterMap;
    D3d12BindingLayoutMappings m_BindingLayoutMap;

    uint32_t m_VertexStride;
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
    void BindTexture(int slot, AlcTextureView* texture);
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

    D3D12_GPU_VIRTUAL_ADDRESS    m_RootCache[32];

    ComPtr<ID3D12DescriptorHeap> m_DescriptorHeap;
    D3D12_CPU_DESCRIPTOR_HANDLE  m_DescriptorCache[32];
    D3D12_CPU_DESCRIPTOR_HANDLE  m_DestCpu;
    D3D12_GPU_DESCRIPTOR_HANDLE  m_DestGpu;

    // Thats funny
    uint64_t m_DirtySlots;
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
    AlcTextureView* CreateTextureView(const AlcTextureViewDesc& desc, AlcTexture* texture) override;
    AlcBuffer* CreateBuffer(const AlcBufferDesc& desc) override;

    void CopyToTexture(AlcTexture* dest, AlcTextureData* data, uint32_t numSubresources) override;

    AlcTexture* GetCurrentBackbuffer() override;
    AlcTextureView* GetCurrentBackbufferView() override;

    inline ID3D12Device5* GetDevice() { return m_D3d12Device.Get(); }
    inline uint32_t GetCbvSrvUavDescriptorSize() { return g_CbvSrvUavDescriptorSize; }

    inline DXDescriptorAllocator* GetDescriptorAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type)
    {
        return m_DescriptorAllocators[type].get();
	}

private:
    void CreateBackbuffers();

private:
    ComPtr<ID3D12Device5>		m_D3d12Device;
    ComPtr<ID3D12CommandQueue>	m_D3d12CommandQueue;
    ComPtr<IDXGISwapChain4>		m_D3d12SwapChain;

    ComPtr<IDXGIFactory4>		m_dxgiFactory;

    ComPtr<ID3D12Fence> fence;
    HANDLE m_FenceEvent;
    //uint64_t m_CurrentFenceValue = 0;
    uint64_t m_FenceValues[frameBufferCount];

    std::unique_ptr<AlcTexture> m_Backbuffers[frameBufferCount];
    std::unique_ptr<AlcTextureView> m_BackbufferViews[frameBufferCount];

    uint8_t m_FrameIndex;

    std::mutex m_CmdListMutex;
    std::vector<std::unique_ptr<D3d12CommandList>> m_CmdListPool;

    std::unique_ptr<DXDescriptorAllocator> m_DescriptorAllocators[D3D12_DESCRIPTOR_HEAP_TYPE_NUM_TYPES];

    uint32_t m_Width;
    uint32_t m_Height;

    uint32_t g_CbvSrvUavDescriptorSize;
    uint32_t g_RtvDescriptorSize;
    uint32_t g_DsvDescriptorSize;

	// Copy command queue and related objects
    ComPtr<ID3D12CommandQueue>	m_D3d12CopyCommandQueue;
    ComPtr<ID3D12CommandAllocator> m_CopyCommandAllocator;
    ComPtr<ID3D12GraphicsCommandList> m_CopyCommandList;
    ComPtr<ID3D12Fence> m_CopyFence;
    HANDLE m_CopyEvent;
    UINT64 m_CopyFenceValue;
};

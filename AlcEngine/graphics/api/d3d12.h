#pragma once
#include <Windows.h>
#include <windowsx.h>
#include <wrl.h>

#include <d3d12.h>
#include <dxgi1_6.h>
#include <D3Dcompiler.h>

#include <cassert>
#include <memory>
#include <vector>

#include "../GfxBase.h"


using Microsoft::WRL::ComPtr;


class D3d12Shader : public AlcShader
{
public:
    //ComPtr<ID3DBlob> m_Blob;

    std::vector<char> m_Bytes;
    D3D12_SHADER_BYTECODE m_Pointer;


public:
    D3d12Shader(std::wstring filepath, std::string entry);
    ~D3d12Shader();
};



class D3d12Texture : public AlcTexture
{
public:
    ComPtr<ID3D12DescriptorHeap> m_SrvDesc;
    ComPtr<ID3D12DescriptorHeap> m_RtvDesc;
    ComPtr<ID3D12DescriptorHeap> m_DsvDesc;
    ComPtr<ID3D12Resource> m_Resource;

    D3D12_CPU_DESCRIPTOR_HANDLE m_RtvDescHandle;

    D3D12_RESOURCE_STATES m_State;

public:
    D3d12Texture();
    D3d12Texture(AlcTextureDesc* desc, ID3D12Device* device);
    ~D3d12Texture();

public:
    void ResourceBarrier(D3D12_RESOURCE_STATES newState);
};



class D3d12Buffer : public AlcBuffer
{
public:
    AlcBufferDesc m_Desc;

    ComPtr<ID3D12DescriptorHeap> m_CbvDesc;
    ComPtr<ID3D12Resource> m_Resource;

    D3D12_GPU_VIRTUAL_ADDRESS m_GPUPtr;
    void* m_CPUPtr;

    D3D12_RESOURCE_STATES m_State;

public:
    D3d12Buffer(AlcBufferDesc desc, ID3D12Device* device);
    ~D3d12Buffer();

    void* Data() override;
};



class D3d12PipelineState : public AlcPipelineState
{
public:
    ComPtr<ID3D12PipelineState> m_D3d12PipelineState;
    ComPtr<ID3D12RootSignature> m_D3d12RootSignature;

    uint32_t numSrv = 0;
    uint32_t numCbv = 0;
    uint32_t numUav = 0;

    uint32_t vertexStride;

public:
    D3d12PipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader, ID3D12Device* device);
    D3d12PipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, ID3D12Device* device);
};



class D3d12CommandBuffer : public AlcCommandBuffer
{
public:
    D3d12CommandBuffer(ID3D12Device* device);

    void BeginRenderPass(RenderPassOptions& options) override;

    void SetRenderPipeline(AlcPipelineState* state) override;
    void SetComputePipeline(AlcPipelineState* state) override;

    void BindDynamicBuffer(int slot, void* buffer, size_t size) override;
    void BindBuffer(int slot, AlcBuffer* buffer) override;
    void BindTexture(int slot, AlcTexture* texture) override;
    void BindVertexBuffer(AlcBuffer* buffer) override;
    void BindIndexBuffer(AlcBuffer* buffer) override;
    void Draw(size_t vertexCount) override;
    void DrawIndexed(size_t indexCount) override;

    void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ) override;

public:

    // Internal
    void Reset(int frameIndex);
    void CopyStagedDescriptors(bool compute);


public:
    D3d12Buffer* m_BoundIndexBuffer = nullptr;
    D3d12PipelineState* m_CurrentPipelineState = nullptr;

    ComPtr<ID3D12CommandAllocator> m_D3d12CommandAllocator[3];
    ComPtr<ID3D12GraphicsCommandList> m_D3d12CommandList;

    // SRVs, UAVs, CBV
    D3D12_CPU_DESCRIPTOR_HANDLE m_DescriptorCacheSRV[32];
    D3D12_CPU_DESCRIPTOR_HANDLE m_DescriptorCacheUAV[32];
    D3D12_CPU_DESCRIPTOR_HANDLE m_DescriptorCacheCBV[32];

    ComPtr<ID3D12DescriptorHeap> m_GPUVisibleHeap_SrvUavCbv[3];
    uint32_t m_DescriptorHandleIncrementSize;

    ID3D12Device* deviceReference;

    uint32_t currentFrame;
};




class D3d12GraphicsDevice : public AlcGraphicsDevice
{
public:
    D3d12GraphicsDevice();

    void Initialize(void* platformWindow) override;
    void Shutdown() override;

    void BeginFrame() override;
    void SubmitFrame(AlcCommandBuffer** commands, size_t count) override;

    void Resize(float width, float height) override;

    AlcCommandBuffer* BeginCommandList() override;

    AlcCommandBuffer* CreateCommandBuffer() override;
    AlcPipelineState* CreateGraphicsPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader) override;
    AlcPipelineState* CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader) override;
    AlcBuffer* CreateBuffer(AlcBufferDesc desc) override;
    AlcTexture* CreateTexture(AlcTextureDesc* desc) override;
    AlcShader* CreateShader(std::wstring filepath, std::string entry) override;
    // Function to copy data to a private texture
    void CopyToTexture(AlcTexture* dest, void* bytes) override;

    AlcTexture* GetCurrentBackbuffer() override;


public:
    ComPtr<ID3D12Device5> m_D3d12Device;
    ComPtr<ID3D12CommandQueue> m_D3d12CommandQueue;
    ComPtr<IDXGISwapChain4> m_D3d12SwapChain;

    ComPtr<ID3D12DescriptorHeap> m_RtvDescriptorHeap;
    ComPtr<ID3D12Resource> m_RenderTargets[3];

    ComPtr<ID3D12Fence> m_Fence;
    HANDLE fenceEvent;
    UINT64 fenceValue = 0;
    UINT64 fenceValues[3];

    D3d12Texture currentBackbuffer;

    uint64_t frameIndex;

    std::vector< std::unique_ptr<D3d12CommandBuffer> > m_CommandLists;
    uint32_t m_UsedCommandLists;
};
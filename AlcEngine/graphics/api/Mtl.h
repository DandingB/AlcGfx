#pragma once
#include <Metal/Metal.h>
#include <MetalKit/MetalKit.h>
#include <QuartzCore/CAMetalLayer.h>

#include <cassert>
#include <memory>
#include <vector>
#include "../GfxBase.h"


// class MtlShader : public AlcShader
// {
// public:
//     id<MTLFunction> m_MtlFunction;

// public:
//     MtlShader(std::wstring filepath, std::string entry, id<MTLDevice> device);
//     ~MtlShader();
// };



class MtlTexture : public AlcTexture
{
public:
    id<MTLTexture> texture;

public:
    MtlTexture();
    MtlTexture(const AlcTextureDesc& desc, id<MTLDevice> device);
    ~MtlTexture();
};



class MtlBuffer : public AlcBuffer
{
public:
    id<MTLBuffer> m_MtlBuffer;

public:
    MtlBuffer(const AlcBufferDesc& desc, id<MTLDevice> device);
    ~MtlBuffer();

    void* Data() override;
};



class MtlPipelineState : public AlcPipelineState
{
public:
    id<MTLRenderPipelineState> m_MtlRenderPipelineState;
    id<MTLComputePipelineState> m_MtlComputePipelineState;

    uint32_t m_MtlVertexBufferIndex;

public:
    MtlPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader, id<MTLDevice> device);
    MtlPipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, id<MTLDevice> device);
};



class MtlCommandBuffer : public AlcCommandBuffer
{
public:
    MtlBuffer* m_BoundIndexBuffer = nullptr;
    MtlPipelineState* m_CurrentPipelineState = nullptr;

    id<MTLCommandBuffer> m_MtlCommandBuffer;
    id<MTLRenderCommandEncoder> m_MtlRenderCommandEncoder;
    id<MTLComputeCommandEncoder> m_MtlComputeCommandEncoder;

    MTLRenderPassDescriptor* m_MtlPassDescriptor;

public:
    MtlCommandBuffer();

    void BeginRenderPass(RenderPassOptions& options) override;

    void SetGraphicsPipeline(AlcPipelineState* state) override;
    void SetComputePipeline(AlcPipelineState* state) override;

    void BindDynamicBuffer(int slot, size_t sizeInBytes, const void* bufferData) override;
    void BindBuffer(int slot, AlcBuffer* buffer) override;
    void BindTexture(int slot, AlcTexture* texture) override;
    void BindVertexBuffer(AlcBuffer* buffer) override;
    void BindIndexBuffer(AlcBuffer* buffer) override;
    void Draw(size_t vertexCount) override;
    void DrawIndexed(size_t indexCount) override;
    void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ) override;
    void TransitionResource(AlcTexture* texture, AlcResourceState before, AlcResourceState after) override;
};

class MtlGraphicsDevice : public AlcGraphicsDevice
{
public:
    MtlGraphicsDevice();
    
    void Initialize(void* platformWindow) override;

    int  BeginFrame() override;
    void SubmitFrame(AlcCommandBuffer** commands, size_t count) override;

    void Resize(unsigned int width, unsigned int height) override;

    void WaitIdle() override;
    
    AlcCommandBuffer* BeginCommandList() override;

    AlcPipelineState* CreateGraphicsPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader) override;
    AlcPipelineState* CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader) override;
    AlcBuffer*        CreateBuffer(const AlcBufferDesc& desc) override;
    AlcTexture*       CreateTexture(const AlcTextureDesc& desc) override;
    
    // Function to copy data to a private texture
    void CopyToTexture(AlcTexture* dest, AlcTextureData* data, uint32_t numSubresource) override;

    AlcTexture* GetCurrentBackbuffer() override;


public:
    id<MTLDevice> device;
    id<MTLCommandQueue> commandQueue;

    CAMetalLayer* metalLayer;
    id<CAMetalDrawable> drawable;

    MtlTexture currentBackbuffer;

    dispatch_semaphore_t frameBoundarySemaphore;
    uint64_t frameIndex;

    std::vector< std::unique_ptr<MtlCommandBuffer> > m_CommandLists;
    uint32_t m_UsedCommandLists;
};
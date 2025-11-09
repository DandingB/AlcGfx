#include "Mtl.h"
#include <type_traits>

static const MTLVertexFormat s_MTLVertexFormatMap[] = 
{
    MTLVertexFormatInvalid, 
    MTLVertexFormatFloat, 
    MTLVertexFormatFloat2, 
    MTLVertexFormatFloat3,
    MTLVertexFormatFloat4,
};

static const MTLPixelFormat s_MTLPixelFormatMap[] = 
{
    MTLPixelFormatRGBA8Unorm,
    MTLPixelFormatRGBA8Unorm_sRGB,
    MTLPixelFormatRGBA32Float,
    MTLPixelFormatDepth32Float,
};

static const uint8_t s_MTLVertexFormatSize[] = 
{
    0,
    1 * sizeof(float),
    2 * sizeof(float),
    3 * sizeof(float),
    4 * sizeof(float),
};

static const MTLTextureType s_MTLTextureTypeMap[] = 
{
    MTLTextureType2D,           // TextureType2D
    MTLTextureType2DArray,      // TextureType2DArray
    MTLTextureType2DMultisample,// TextureType2DMultisample
    MTLTextureTypeCube,         // TextureTypeCube
    MTLTextureType3D,           // TextureType3D
};

static const MTLTextureUsage s_MTLTextureUsageMap[] = 
{
    MTLTextureUsageShaderRead,      // ShaderRead
    MTLTextureUsageShaderWrite,     // ShaderWrite
    MTLTextureUsageRenderTarget,    // RenderTarget
};

static const MTLStorageMode s_MTLStorageModeMap[] = 
{
    MTLStorageModePrivate,
    MTLStorageModeShared,
};




static const uint8_t kMaxInflightBuffers = 3;


id<MTLDepthStencilState> depthStencilState;
id<MTLSamplerState> sampler;


MtlTexture::MtlTexture() : texture(nullptr)
{
}

MtlTexture::MtlTexture(AlcTextureDesc* desc, id<MTLDevice> device)
{
    m_Descriptor = *desc;

    MTLTextureDescriptor* textureDesc = [[MTLTextureDescriptor alloc] init];
    textureDesc.textureType = s_MTLTextureTypeMap[desc->type];
    textureDesc.pixelFormat = s_MTLPixelFormatMap[desc->pixelFormat];
    textureDesc.width = desc->width;
    textureDesc.height = desc->height;
    textureDesc.depth = desc->depth;
    textureDesc.arrayLength = desc->arraySize;
    textureDesc.sampleCount = desc->sampleCount;
    textureDesc.mipmapLevelCount = desc->mipmapLevelCount;
    
    // Combine all usage flags
    MTLTextureUsage usage = 0;
    if (desc->usage & AlcTextureUsage::ShaderRead)
        usage |= MTLTextureUsageShaderRead;
    if (desc->usage & AlcTextureUsage::ShaderWrite)
        usage |= MTLTextureUsageShaderWrite;
    if (desc->usage & AlcTextureUsage::RenderTarget)
        usage |= MTLTextureUsageRenderTarget;
    
    textureDesc.usage = usage;
    textureDesc.storageMode = s_MTLStorageModeMap[desc->access];

    texture = [device newTextureWithDescriptor:textureDesc];

    [textureDesc release];
}


MtlTexture::~MtlTexture()
{
    [texture release];
}


MtlBuffer::MtlBuffer(AlcBufferDesc desc, id<MTLDevice> device)
{
    m_MtlBuffer = [device newBufferWithLength:desc.size options:s_MTLStorageModeMap[desc.access]];
}

MtlBuffer::~MtlBuffer()
{
    [m_MtlBuffer release];
}

void* MtlBuffer::Data()
{
    return [m_MtlBuffer contents];
}


MtlPipelineState::MtlPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, id<MTLDevice> device) 
    : m_MtlComputePipelineState(nil)
{
    NSError* error;
    m_BindingLayout = bindingLayout;

    // Search for available slot for vertex buffer, max 512
    m_MtlVertexBufferIndex = -1;
    for (uint32_t i = 0; i < 512; i++)
    {
        bool free = true;
        for (uint32_t j = 0; j < m_BindingLayout.size(); j++)
        {
            if (m_BindingLayout[j].stages == AlcShaderStage::Vertex 
                && m_BindingLayout[j].type == AlcResourceType::Buffer 
                && m_BindingLayout[j].shaderRegister == i)
            {
                free = false;
            }
        }
        if (free)
        {
            m_MtlVertexBufferIndex = i;
            break;
        }
    }


    id<MTLLibrary> library = [device newLibraryWithURL:[NSURL fileURLWithPath:@"./bin/shader.metallib"] error:&error];
    if(!library) {
        [NSException raise:@"Failed to compile shaders" format:@"%@", [error localizedDescription]];
    }

    MTLRenderPipelineDescriptor* pipelineDescriptor = [[MTLRenderPipelineDescriptor alloc] init];
    pipelineDescriptor.vertexFunction = [library newFunctionWithName:@"VSMain"];
    pipelineDescriptor.fragmentFunction = [library newFunctionWithName:@"PSMain"];
    pipelineDescriptor.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm_sRGB;
    pipelineDescriptor.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;

    // Attach the vertex descriptor to the pipeline descriptor
    MTLVertexDescriptor* vertexDescriptor = [[MTLVertexDescriptor alloc] init];
    size_t offset = 0;

    for (int i = 0; i < inputLayout.size(); i++)
    {
        AlcElement& element = inputLayout[i];
        vertexDescriptor.attributes[i].format = s_MTLVertexFormatMap[element.format];
        vertexDescriptor.attributes[i].bufferIndex = m_MtlVertexBufferIndex;
        vertexDescriptor.attributes[i].offset = offset;
        offset += s_MTLVertexFormatSize[element.format];

        vertexDescriptor.layouts[m_MtlVertexBufferIndex].stride = offset;
        vertexDescriptor.layouts[m_MtlVertexBufferIndex].stepFunction = MTLVertexStepFunctionPerVertex;
    }

    pipelineDescriptor.vertexDescriptor = vertexDescriptor;

    m_MtlRenderPipelineState = [device newRenderPipelineStateWithDescriptor:pipelineDescriptor error:&error];
    if (!m_MtlRenderPipelineState) {
        NSLog(@"Failed to create render pipeline state: %@", error.localizedDescription);
    }

    [vertexDescriptor release];
}

MtlPipelineState::MtlPipelineState(AlcBindingLayout bindingLayout, id<MTLDevice> device)
    : m_MtlRenderPipelineState(nil)
{
    NSError* error;
    m_BindingLayout = bindingLayout;

    id<MTLLibrary> library = [device newLibraryWithURL:[NSURL fileURLWithPath:@"./bin/shadercompute.metallib"] error:&error];
    if(!library) {
        [NSException raise:@"Failed to compile shaders" format:@"%@", [error localizedDescription]];
    }

    id<MTLFunction> computeFunc = [library newFunctionWithName:@"generateImage"];
    m_MtlComputePipelineState = [device newComputePipelineStateWithFunction:computeFunc error:&error];
}

MtlCommandBuffer::MtlCommandBuffer()
{
    m_MtlCommandBuffer = nil;
    m_MtlRenderCommandEncoder = nil;
    m_MtlComputeCommandEncoder = nil;
    m_MtlPassDescriptor = [[MTLRenderPassDescriptor alloc] init];
}

void MtlCommandBuffer::BeginRenderPass(RenderPassOptions& options)
{
    for (int i = 0; i < 8; i++)
    {
        MtlTexture* texture = static_cast<MtlTexture*>(options.colorAttachment[i]);
        if (!texture) 
        {
            m_MtlPassDescriptor.colorAttachments[i] = nil;
            continue;
        }

        m_MtlPassDescriptor.colorAttachments[i].texture = texture->texture;
        m_MtlPassDescriptor.colorAttachments[i].loadAction = options.clear ? MTLLoadActionClear : MTLLoadActionLoad;
        m_MtlPassDescriptor.colorAttachments[i].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
        m_MtlPassDescriptor.colorAttachments[i].storeAction = MTLStoreActionStore;
    }

    m_MtlPassDescriptor.depthAttachment.texture = (static_cast<MtlTexture*>(options.depthAttachment))->texture;
    m_MtlPassDescriptor.depthAttachment.loadAction = MTLLoadActionClear;

    m_MtlRenderCommandEncoder = [m_MtlCommandBuffer renderCommandEncoderWithDescriptor: m_MtlPassDescriptor];
}

void MtlCommandBuffer::SetRenderPipeline(AlcPipelineState* state)
{
    if (!state)
    {
        return;
    }

    if (m_MtlComputeCommandEncoder)
    {
        [m_MtlComputeCommandEncoder endEncoding];
        m_MtlComputeCommandEncoder = nil;
    }
    if (!m_MtlRenderCommandEncoder)
    {
        for (int i = 0; i < 8; i++)
            m_MtlPassDescriptor.colorAttachments[i].loadAction = MTLLoadActionLoad;

        m_MtlRenderCommandEncoder = [m_MtlCommandBuffer renderCommandEncoderWithDescriptor: m_MtlPassDescriptor];
    }

    m_CurrentPipelineState = static_cast<MtlPipelineState*>(state);

    [m_MtlRenderCommandEncoder setRenderPipelineState: m_CurrentPipelineState->m_MtlRenderPipelineState];
    [m_MtlRenderCommandEncoder setDepthStencilState: depthStencilState];
    [m_MtlRenderCommandEncoder setVertexSamplerState:sampler atIndex:0];
    [m_MtlRenderCommandEncoder setFragmentSamplerState:sampler atIndex:0];
}

void MtlCommandBuffer::SetComputePipeline(AlcPipelineState* state)
{
    if (!state)
    {
        return;
    }

    if (m_MtlRenderCommandEncoder)
    {
        [m_MtlRenderCommandEncoder endEncoding];
        m_MtlRenderCommandEncoder = nil;
    }
    if (!m_MtlComputeCommandEncoder)
    {
        m_MtlComputeCommandEncoder = [m_MtlCommandBuffer computeCommandEncoder];
    }

    m_CurrentPipelineState = static_cast<MtlPipelineState*>(state);

    [m_MtlComputeCommandEncoder setComputePipelineState: m_CurrentPipelineState->m_MtlComputePipelineState];
}

void MtlCommandBuffer::BindDynamicBuffer(int slot, void* buffer, size_t size)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size());
    
    AlcBindingDesc& binding = m_CurrentPipelineState->m_BindingLayout.at(slot);

    if (binding.stages & AlcShaderStage::Vertex)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setVertexBytes:(buffer) length:(size) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Pixel)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setFragmentBytes:(buffer) length:(size) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Compute)
    {
        assert(m_MtlComputeCommandEncoder);
        [m_MtlComputeCommandEncoder setBytes:(buffer) length:(size) atIndex:(binding.shaderRegister)];
    }
}

void MtlCommandBuffer::BindBuffer(int slot, AlcBuffer* buffer)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size());

    MtlBuffer* mtlBuffer = static_cast<MtlBuffer*>(buffer);
    
    AlcBindingDesc& binding = m_CurrentPipelineState->m_BindingLayout.at(slot);
    if (binding.stages & AlcShaderStage::Vertex)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setVertexBuffer:(mtlBuffer->m_MtlBuffer) offset:(0) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Pixel)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setFragmentBuffer:(mtlBuffer->m_MtlBuffer) offset:(0) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Compute)
    {
        assert(m_MtlComputeCommandEncoder);
        [m_MtlComputeCommandEncoder setBuffer:(mtlBuffer->m_MtlBuffer) offset:(0) atIndex:(binding.shaderRegister)];
    }
}

void MtlCommandBuffer::BindTexture(int slot, AlcTexture* texture)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size());

    MtlTexture* mtlTexture = static_cast<MtlTexture*>(texture);
    
    AlcBindingDesc& binding = m_CurrentPipelineState->m_BindingLayout.at(slot);
    if (binding.stages & AlcShaderStage::Vertex)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setVertexTexture:(mtlTexture->texture) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Pixel)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setFragmentTexture:(mtlTexture->texture) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Compute)
    {
        assert(m_MtlComputeCommandEncoder);
        [m_MtlComputeCommandEncoder setTexture:(mtlTexture->texture) atIndex:(binding.shaderRegister)];
    }
}

void MtlCommandBuffer::BindVertexBuffer(AlcBuffer* buffer)
{
    MtlBuffer* mtlBuffer = static_cast<MtlBuffer*>(buffer);
    assert(m_MtlRenderCommandEncoder);
    [m_MtlRenderCommandEncoder setVertexBuffer:(mtlBuffer->m_MtlBuffer) offset:(0) atIndex:(m_CurrentPipelineState->m_MtlVertexBufferIndex)];
}

void MtlCommandBuffer::BindIndexBuffer(AlcBuffer* buffer)
{
    m_BoundIndexBuffer = static_cast<MtlBuffer*>(buffer);
}

void MtlCommandBuffer::Draw(size_t vertexCount)
{
    assert(m_MtlRenderCommandEncoder);
    [m_MtlRenderCommandEncoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vertexCount];
}

void MtlCommandBuffer::DrawIndexed(size_t indexCount)
{
    assert(m_MtlRenderCommandEncoder);
    [m_MtlRenderCommandEncoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:indexCount indexType:MTLIndexTypeUInt16 indexBuffer:m_BoundIndexBuffer->m_MtlBuffer indexBufferOffset:0];
}

void MtlCommandBuffer::Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ)
{
    assert(m_MtlComputeCommandEncoder);
    [m_MtlComputeCommandEncoder dispatchThreads:MTLSizeMake(threadGroupCountX,threadGroupCountY,threadGroupCountZ) threadsPerThreadgroup:MTLSizeMake(1,1,1)];
}

MtlGraphicsDevice::MtlGraphicsDevice()
{
}

void MtlGraphicsDevice::Initialize(void* platformWindow)
{
    NSError* error;
    NSWindow* window = (NSWindow*)platformWindow;
    NSRect frame = [window.contentView frame];
    float scale = [window backingScaleFactor];

    device = MTLCreateSystemDefaultDevice();

    metalLayer = [CAMetalLayer layer];
    metalLayer.device = device;
    metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm_sRGB;
    metalLayer.drawableSize = CGSizeMake(frame.size.width * scale, frame.size.height * scale);
    window.contentView.layer = metalLayer;
    window.contentView.wantsLayer = YES;

    commandQueue = [device newCommandQueue];

    MTLDepthStencilDescriptor* depthStencilDescriptor = [[MTLDepthStencilDescriptor alloc] init];
    [depthStencilDescriptor setDepthCompareFunction: MTLCompareFunctionLessEqual];
    [depthStencilDescriptor setDepthWriteEnabled: YES];
    depthStencilState = [device newDepthStencilStateWithDescriptor: depthStencilDescriptor];


    MTLSamplerDescriptor *samplerDesc = [[MTLSamplerDescriptor alloc] init];
    samplerDesc.minFilter    = MTLSamplerMinMagFilterLinear;
    samplerDesc.magFilter    = MTLSamplerMinMagFilterLinear;
    samplerDesc.mipFilter    = MTLSamplerMipFilterLinear; // or MTLSamplerMipFilterNotMipmapped  
    samplerDesc.sAddressMode = MTLSamplerAddressModeClampToEdge;
    samplerDesc.tAddressMode = MTLSamplerAddressModeClampToEdge;
    samplerDesc.lodMinClamp = 0.0f;
    samplerDesc.lodMaxClamp = FLT_MAX;
    samplerDesc.maxAnisotropy = 1;
    sampler = [device newSamplerStateWithDescriptor:samplerDesc];


    frameBoundarySemaphore = dispatch_semaphore_create(kMaxInflightBuffers);
    frameIndex = 0;
}

void MtlGraphicsDevice::Shutdown()
{
}

void MtlGraphicsDevice::Resize(float width, float height)
{
    metalLayer.drawableSize = CGSizeMake(width, height);
}

void MtlGraphicsDevice::BeginFrame()
{
    dispatch_semaphore_wait(frameBoundarySemaphore, DISPATCH_TIME_FOREVER);
    frameIndex = (frameIndex + 1) % kMaxInflightBuffers;

    drawable = [metalLayer nextDrawable];
    currentBackbuffer.texture = [drawable texture];
}

void MtlGraphicsDevice::SubmitFrame(AlcCommandBuffer** commands, size_t count)
{
    for (int i = 0; i < count; i++)
    {
        MtlCommandBuffer* mtlCommandBuffer = (MtlCommandBuffer*)commands[i];
        id<MTLCommandBuffer>& commandBuffer = mtlCommandBuffer->m_MtlCommandBuffer;
        id<MTLRenderCommandEncoder>& renderEncoder = mtlCommandBuffer->m_MtlRenderCommandEncoder;
        id<MTLComputeCommandEncoder>& computeEncoder = mtlCommandBuffer->m_MtlComputeCommandEncoder;
        
        if (renderEncoder)
        {
            [renderEncoder endEncoding];
            renderEncoder = nil;
        }
        if (computeEncoder)
        {
            [computeEncoder endEncoding];
            computeEncoder = nil;
        }

        if (i == count - 1)
        {
            [commandBuffer presentDrawable:drawable];
            [commandBuffer addCompletedHandler:^(id<MTLCommandBuffer> commandBuffer) {
                // GPU work is complete
                // Signal the semaphore to start the CPU work
                dispatch_semaphore_signal(frameBoundarySemaphore);
            }];
        }
        [commandBuffer commit];
    }

    m_UsedCommandLists = 0;
}

AlcCommandBuffer* MtlGraphicsDevice::BeginCommandList()
{
    if (m_UsedCommandLists >= m_CommandLists.size())
    {
        printf("Make cl %d\n", m_UsedCommandLists);
        m_CommandLists.emplace_back(std::make_unique<MtlCommandBuffer>());
    }
    printf("Set commandBuffer %d\n", m_UsedCommandLists);
    m_CommandLists[m_UsedCommandLists]->m_MtlCommandBuffer = [commandQueue commandBuffer];
    return static_cast<AlcCommandBuffer*>(m_CommandLists[m_UsedCommandLists++].get());
}

AlcCommandBuffer* MtlGraphicsDevice::CreateCommandBuffer()
{
    MtlCommandBuffer* out = new MtlCommandBuffer;
    return out;
}

AlcPipelineState* MtlGraphicsDevice::CreateGraphicsPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout)
{
    MtlPipelineState* out = new MtlPipelineState(inputLayout, bindingLayout, device);
    return out;
}

AlcPipelineState* MtlGraphicsDevice::CreateComputePipelineState(AlcBindingLayout bindingLayout)
{
    MtlPipelineState* out = new MtlPipelineState(bindingLayout, device);
    return out;
}

AlcBuffer* MtlGraphicsDevice::CreateBuffer(AlcBufferDesc desc)
{
    MtlBuffer* out = new MtlBuffer(desc, device);
    return out;
}

AlcTexture* MtlGraphicsDevice::CreateTexture(AlcTextureDesc* desc)
{
    MtlTexture* out = new MtlTexture(desc, device);
    return out;
}

void MtlGraphicsDevice::CopyToTexture(AlcTexture* dest, void* bytes)
{
    MtlTexture* destTexture = (MtlTexture*)dest;
    
    AlcTextureDesc desc = dest->GetDescriptor();
    id<MTLTexture> stagingTexture;

    MTLTextureDescriptor* textureDesc = [[MTLTextureDescriptor alloc] init];
    textureDesc.textureType = s_MTLTextureTypeMap[desc.type];
    textureDesc.pixelFormat = s_MTLPixelFormatMap[desc.pixelFormat];
    textureDesc.width = desc.width;
    textureDesc.height = desc.height;
    textureDesc.depth = desc.depth;
    textureDesc.arrayLength = desc.arraySize;
    textureDesc.sampleCount = desc.sampleCount;
    textureDesc.mipmapLevelCount = desc.mipmapLevelCount;
    textureDesc.usage = s_MTLTextureUsageMap[desc.usage];
    textureDesc.storageMode = MTLStorageModeShared;

    stagingTexture = [device newTextureWithDescriptor:textureDesc];

    MTLRegion region = MTLRegionMake2D(0, 0, desc.width, desc.height);
    NSUInteger bytesPerRow = desc.width * 4;

    [stagingTexture replaceRegion:region mipmapLevel:0 withBytes:bytes bytesPerRow:bytesPerRow];

    id<MTLCommandBuffer> cb = [commandQueue commandBuffer];
    id<MTLBlitCommandEncoder> bce = [cb blitCommandEncoder];

    [bce copyFromTexture:stagingTexture toTexture:destTexture->texture];

    [bce endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
}

AlcTexture* MtlGraphicsDevice::GetCurrentBackbuffer()
{
    return &currentBackbuffer;
}

AlcGraphicsDevice* MakeGraphicsDevice()
{
    return new MtlGraphicsDevice;
}
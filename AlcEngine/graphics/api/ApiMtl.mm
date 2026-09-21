#include "ApiMtl.h"
#include <Metal/Metal.h>
#include <cstdint>
#include <cmath>
#include <type_traits>

#define IMGUI_IMPL
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_osx.h"
#include "imgui/backends/imgui_impl_metal.h"

static const MTLVertexFormat s_MTLVertexFormatMap[] = 
{
    MTLVertexFormatInvalid, 
    MTLVertexFormatFloat, 
    MTLVertexFormatFloat2, 
    MTLVertexFormatFloat3,
    MTLVertexFormatFloat4,

    MTLVertexFormatInt,
    MTLVertexFormatInt2,
    MTLVertexFormatInt3,
    MTLVertexFormatInt4,
};

static const MTLPixelFormat s_MTLPixelFormatMap[] = 
{
    MTLPixelFormatInvalid,
    MTLPixelFormatRGBA32Float,
    MTLPixelFormatRGBA16Float,
    MTLPixelFormatRGBA8Unorm,
    MTLPixelFormatRGBA8Unorm_sRGB,
    MTLPixelFormatDepth32Float,
    MTLPixelFormatBC1_RGBA,
    MTLPixelFormatBC1_RGBA_sRGB,
    MTLPixelFormatBC2_RGBA,
    MTLPixelFormatBC2_RGBA_sRGB,
    MTLPixelFormatBC3_RGBA,
    MTLPixelFormatBC3_RGBA_sRGB,
};

static const uint8_t s_MTLVertexFormatSize[] = 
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

static const MTLTextureType s_MTLTextureTypeMap[] = 
{
    MTLTextureType1D,
    MTLTextureType2D,
    MTLTextureType3D,
};

static const MTLTextureType s_MTLTextureViewTypeMap[] = 
{
    MTLTextureType1D,
    MTLTextureType2D,
    MTLTextureType2DMultisample,
    MTLTextureTypeCube,
    MTLTextureType3D,

    MTLTextureType1DArray,
    MTLTextureType2DArray,
    MTLTextureType2DMultisampleArray,
    MTLTextureTypeCubeArray,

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


static const MTLBlendFactor s_MTLBlendMap[] =
{
    MTLBlendFactorZero,
    MTLBlendFactorOne,
    MTLBlendFactorSourceColor,
    MTLBlendFactorOneMinusSourceColor,
    MTLBlendFactorSourceAlpha,
    MTLBlendFactorOneMinusSourceAlpha,
    MTLBlendFactorDestinationColor,
    MTLBlendFactorOneMinusDestinationColor,
    MTLBlendFactorDestinationAlpha,
    MTLBlendFactorOneMinusDestinationAlpha,
};

static const MTLBlendOperation s_MTLBlendOpMap[] =
{
    MTLBlendOperationAdd,
    MTLBlendOperationSubtract,
    MTLBlendOperationReverseSubtract,
    MTLBlendOperationMin,
	MTLBlendOperationMax,
};

static const MTLCullMode s_MTLCullModeMap[] =
{
    MTLCullModeNone,
    MTLCullModeFront,
	MTLCullModeBack,
};

static const MTLWinding s_MTLWindingMap[] =
{
    MTLWindingClockwise,
    MTLWindingCounterClockwise,
};

static const MTLSamplerMinMagFilter s_MTLMinMagFilter[] =
{
    MTLSamplerMinMagFilterNearest,
    MTLSamplerMinMagFilterLinear,
};

static const MTLSamplerMipFilter s_MTLMipFilter[] =
{
    MTLSamplerMipFilterNearest,
    MTLSamplerMipFilterLinear,
};

static const MTLSamplerAddressMode s_MTLAddressMode[] =
{
    MTLSamplerAddressModeRepeat,
    MTLSamplerAddressModeMirrorRepeat,
    MTLSamplerAddressModeClampToEdge,
    MTLSamplerAddressModeClampToBorderColor,
    MTLSamplerAddressModeMirrorClampToEdge,
};

static const MTLSamplerBorderColor s_MTLBorderColor[] =
{
    MTLSamplerBorderColorTransparentBlack,
    MTLSamplerBorderColorOpaqueBlack,
    MTLSamplerBorderColorOpaqueWhite,
};

static const MTLCompareFunction s_MTLCompareFunction[] =
{
    MTLCompareFunctionNever, 
    MTLCompareFunctionLess,
    MTLCompareFunctionEqual, 
    MTLCompareFunctionLessEqual,
    MTLCompareFunctionGreater, 
    MTLCompareFunctionNotEqual,
    MTLCompareFunctionGreaterEqual, 
    MTLCompareFunctionAlways,
};

static const uint8_t kMaxInflightBuffers = 3;

static uint64_t g_CurrentFenceValue = 0;
static uint64_t g_CompletedFenceValue = 0;

id<MTLDepthStencilState> depthStencilState;
id<MTLSamplerState> sampler;

NSString* WStringToNSString(std::wstring wstr)
{
    return [[NSString alloc] initWithBytes:wstr.data() length:wstr.size() * sizeof(wchar_t) encoding:NSUTF32LittleEndianStringEncoding];
}

// MtlShader::MtlShader(std::wstring filepath, std::string entry, id<MTLDevice> device)
// {
//     NSError* error;
//     id<MTLLibrary> library = [device newLibraryWithURL:[NSURL fileURLWithPath:WStringToNSString(filepath)] error:&error];
//     if(!library) {
//         [NSException raise:@"Failed to compile shaders" format:@"%@", [error localizedDescription]];
//     }

//     NSString* entryns = [NSString stringWithCString:(entry.c_str()) encoding:[NSString defaultCStringEncoding]];


//     m_MtlFunction = [library newFunctionWithName:entryns];
// }

// MtlShader::~MtlShader()
// {
//     [m_MtlFunction release];
// }

MtlBuffer::MtlBuffer(const AlcBufferDesc& desc, id<MTLDevice> device)
{
    MTLResourceOptions options = 
        (desc.cpu_access == AlcCpuAccess::Private) ? 
            MTLResourceStorageModePrivate : 
            MTLResourceStorageModeShared;

    m_MtlBuffer = [device newBufferWithLength:desc.size options:options];
}

MtlBuffer::~MtlBuffer()
{
    [m_MtlBuffer release];
}

void* MtlBuffer::Data()
{
    return [m_MtlBuffer contents];
}

MtlTextureView::MtlTextureView() : view(nullptr)
{
}


MtlTextureView::MtlTextureView(const AlcTextureViewDesc& desc, MtlTexture* texture, id<MTLDevice> device)
{
    // MTLTextureViewDescriptor* mtlDesc = [[MTLTextureViewDescriptor alloc] init];

    // mtlDesc.textureType = s_MTLTextureViewTypeMap[desc.viewType];
    // mtlDesc.pixelFormat = s_MTLPixelFormatMap[static_cast<uint32_t>(desc.pixelFormat)];

    // mtlDesc.levelRange = NSMakeRange(desc.baseMipLevel, desc.mipCount);
    // mtlDesc.sliceRange = NSMakeRange(desc.baseArraylayer, desc.arraySize);

    // view = [texture->texture newTextureViewWithDescriptor:(mtlDesc)];

    // [mtlDesc release];

    view = [texture->texture
            newTextureViewWithPixelFormat: s_MTLPixelFormatMap[static_cast<uint32_t>(desc.pixelFormat)]
            textureType: s_MTLTextureViewTypeMap[desc.viewType]
            levels: NSMakeRange(desc.baseMipLevel, desc.mipCount)
            slices: NSMakeRange(desc.baseArrayLayer, desc.arraySize)];
}

MtlTextureView::~MtlTextureView()
{
    [view release];
}


MtlTexture::MtlTexture() : texture(nullptr)
{
}

MtlTexture::MtlTexture(const AlcTextureDesc& desc, id<MTLDevice> device)
{
    m_Desc = desc;

    MTLTextureDescriptor* textureDesc = [[MTLTextureDescriptor alloc] init];

    switch (desc.type)
    {
    case AlcTextureDesc::TextureType1D:
        if (desc.arraySize <= 1)
            textureDesc.textureType = MTLTextureType1D;
        else
            textureDesc.textureType = MTLTextureType1DArray;
        break;

    case AlcTextureDesc::TextureType2D:
        if (desc.arraySize <= 1)
            textureDesc.textureType = MTLTextureType2D;
        else
            textureDesc.textureType = MTLTextureType2DArray;
        break;

    case AlcTextureDesc::TextureType3D:
        textureDesc.textureType = MTLTextureType3D;
        break;

    }

    textureDesc.pixelFormat = s_MTLPixelFormatMap[static_cast<uint32_t>(desc.pixelFormat)];
    textureDesc.width = desc.width;
    textureDesc.height = desc.height;
    textureDesc.depth = desc.depth;
    textureDesc.arrayLength = desc.arraySize;
    textureDesc.sampleCount = desc.sampleCount;
    textureDesc.mipmapLevelCount = desc.mipmapLevelCount;
    
    // Combine all usage flags
    MTLTextureUsage usage = 0;
    if (desc.usage & AlcTextureUsage::ShaderRead)
        usage |= MTLTextureUsageShaderRead;
    if (desc.usage & AlcTextureUsage::ShaderWrite)
        usage |= MTLTextureUsageShaderWrite;
    if (desc.usage & AlcTextureUsage::RenderTarget || desc.usage & AlcTextureUsage::DepthStencil)
        usage |= MTLTextureUsageRenderTarget;
    
    textureDesc.usage = usage;
    textureDesc.storageMode = s_MTLStorageModeMap[(uint32_t)(desc.access)];

    texture = [device newTextureWithDescriptor:textureDesc];

    [textureDesc release];
}


MtlTexture::~MtlTexture()
{
    [texture release];
}




id<MTLFunction> GetMTLFunction(AlcShader* bytecode, id<MTLDevice> device)
{
    NSError* error;
    dispatch_data_t data = dispatch_data_create(bytecode->GetData(), bytecode->GetSizeBytes(), NULL, DISPATCH_DATA_DESTRUCTOR_DEFAULT); 
    id<MTLLibrary> library = [device newLibraryWithData:(data) error:(&error)];
    if(!library) 
    {
        [NSException raise:@"Failed to compile shaders" format:@"%@", [error localizedDescription]];
    }

    NSArray<NSString *> *fnNames = library.functionNames;
    if (fnNames.count == 0) 
    {
        NSLog(@"Library contains no functions.");
        return nil;
    }
    if (fnNames.count > 1) 
    {
        NSLog(@"Warning: library contains more than one function; using the first one.");
    }

    NSString* singleFnName = fnNames[0];
    NSLog(@"Using function: %@", singleFnName);

    id<MTLFunction> func = [library newFunctionWithName:singleFnName];

    return func;
}


MtlPipelineState::MtlPipelineState(const AlcGraphicsPipelineDesc& desc, id<MTLDevice> device) 
    : m_MtlComputePipelineState(nil)
{
    NSError* error;

    m_BindingLayout = desc.bindingLayout;

    // Search for available slot for vertex buffer, max 512
    m_MtlVertexBufferIndex = -1;
    for (uint32_t i = 0; i < 512; i++)
    {
        bool free = true;
        for (uint32_t j = 0; j < m_BindingLayout.size(); j++)
        {
            if (m_BindingLayout[j].stages == AlcShaderStage::Vertex 
                && m_BindingLayout[j].type == AlcBindingType::Buffer 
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


    id<MTLFunction> vertexFunc = GetMTLFunction(desc.vertexShader, device);
    id<MTLFunction> pixelFunc = GetMTLFunction(desc.pixelShader, device);
    
    MTLRenderPipelineDescriptor* pipelineDescriptor = [[MTLRenderPipelineDescriptor alloc] init];
    pipelineDescriptor.vertexFunction = vertexFunc;
    pipelineDescriptor.fragmentFunction = pixelFunc;

    if (desc.depthStencil)
    {
        pipelineDescriptor.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    }
    for (int i = 0; i < desc.renderTargets.size(); i++)
    {
        AlcRenderTargetDesc rtDesc = desc.renderTargets[i];

        MTLRenderPipelineColorAttachmentDescriptor* colorAttachment = pipelineDescriptor.colorAttachments[i];

        colorAttachment.pixelFormat = s_MTLPixelFormatMap[static_cast<uint32_t>(rtDesc.format)];

        colorAttachment.blendingEnabled = rtDesc.blendEnable;
        colorAttachment.sourceRGBBlendFactor = s_MTLBlendMap[static_cast<uint32_t>(rtDesc.srcBlend)];
        colorAttachment.destinationRGBBlendFactor = s_MTLBlendMap[static_cast<uint32_t>(rtDesc.destBlend)];
        colorAttachment.rgbBlendOperation = s_MTLBlendOpMap[static_cast<uint32_t>(rtDesc.blendOp)];
        colorAttachment.sourceAlphaBlendFactor = s_MTLBlendMap[static_cast<uint32_t>(rtDesc.srcBlendAlpha)];
        colorAttachment.destinationAlphaBlendFactor = s_MTLBlendMap[static_cast<uint32_t>(rtDesc.destBlendAlpha)];
        colorAttachment.alphaBlendOperation = s_MTLBlendOpMap[static_cast<uint32_t>(rtDesc.blendOpAlpha)];
    }
    
    // Attach the vertex descriptor to the pipeline descriptor
    MTLVertexDescriptor* vertexDescriptor = [[MTLVertexDescriptor alloc] init];
    size_t offset = 0;

    for (int i = 0; i < desc.inputLayout.size(); i++)
    {
        const AlcElement& element = desc.inputLayout[i];
        vertexDescriptor.attributes[i].format = s_MTLVertexFormatMap[element.format];
        vertexDescriptor.attributes[i].bufferIndex = m_MtlVertexBufferIndex;
        vertexDescriptor.attributes[i].offset = offset;
        offset += s_MTLVertexFormatSize[element.format];

        vertexDescriptor.layouts[m_MtlVertexBufferIndex].stride = offset;
        vertexDescriptor.layouts[m_MtlVertexBufferIndex].stepFunction = MTLVertexStepFunctionPerVertex;
    }

    pipelineDescriptor.vertexDescriptor = vertexDescriptor;

    m_CullMode = s_MTLCullModeMap[static_cast<uint32_t>(desc.cullMode)];
    m_Winding = s_MTLWindingMap[static_cast<uint32_t>(desc.windingOrder)];


    for (int i = 0; i < desc.staticSamplers.size(); i++)
    {
        const AlcSampler& samplerDesc = desc.staticSamplers[i];

        MTLSamplerDescriptor* mtlSamplerDesc = [[MTLSamplerDescriptor alloc] init];
        mtlSamplerDesc.minFilter    = s_MTLMinMagFilter[static_cast<uint32_t>(samplerDesc.minFilter)];
        mtlSamplerDesc.magFilter    = s_MTLMinMagFilter[static_cast<uint32_t>(samplerDesc.magFilter)];
        mtlSamplerDesc.mipFilter    = s_MTLMipFilter[static_cast<uint32_t>(samplerDesc.mipFilter)]; // or MTLSamplerMipFilterNotMipmapped  
        mtlSamplerDesc.sAddressMode = s_MTLAddressMode[static_cast<uint32_t>(samplerDesc.addressModeU)];
        mtlSamplerDesc.tAddressMode = s_MTLAddressMode[static_cast<uint32_t>(samplerDesc.addressModeV)];
        mtlSamplerDesc.rAddressMode = s_MTLAddressMode[static_cast<uint32_t>(samplerDesc.addressModeW)];
        //mtlSamplerDesc.lodBias      = samplerDesc.mipLODBias;
        mtlSamplerDesc.lodMinClamp  = samplerDesc.minLOD;
        mtlSamplerDesc.lodMaxClamp  = samplerDesc.maxLOD;
        mtlSamplerDesc.maxAnisotropy = samplerDesc.maxAnisotropy;
        mtlSamplerDesc.borderColor  = s_MTLBorderColor[static_cast<uint32_t>(samplerDesc.borderColor)];
        mtlSamplerDesc.compareFunction = s_MTLCompareFunction[static_cast<uint32_t>(samplerDesc.compareFunction)];
        m_StaticSamplers.emplace_back( samplerDesc.stages, [device newSamplerStateWithDescriptor:(mtlSamplerDesc)] );
    }

    m_MtlRenderPipelineState = [device newRenderPipelineStateWithDescriptor:pipelineDescriptor error:&error];
    if (!m_MtlRenderPipelineState) {
        NSLog(@"Failed to create render pipeline state: %@", error.localizedDescription);
    }

    [vertexDescriptor release];
}

MtlPipelineState::MtlPipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader, id<MTLDevice> device)
    : m_MtlRenderPipelineState(nil)
{
    NSError* error;
    id<MTLFunction> computeFunc = GetMTLFunction(computeShader, device);
    m_BindingLayout = bindingLayout;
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
    if (m_MtlRenderCommandEncoder)
    {
        [m_MtlRenderCommandEncoder endEncoding];
        m_MtlRenderCommandEncoder = nil;
    }

    for (int i = 0; i < 8; i++)
    {
        MtlTextureView* texture = static_cast<MtlTextureView*>(options.colorAttachment[i]);
        if (!texture) 
        {
            m_MtlPassDescriptor.colorAttachments[i] = nil;
            continue;
        }

        m_MtlPassDescriptor.colorAttachments[i].texture = texture->view;
        m_MtlPassDescriptor.colorAttachments[i].loadAction = options.clear ? MTLLoadActionClear : MTLLoadActionLoad;
        m_MtlPassDescriptor.colorAttachments[i].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
        m_MtlPassDescriptor.colorAttachments[i].storeAction = MTLStoreActionStore;
    }

    if (options.depthAttachment)
    {
        m_MtlPassDescriptor.depthAttachment.texture = (static_cast<MtlTextureView*>(options.depthAttachment))->view;
        m_MtlPassDescriptor.depthAttachment.loadAction = MTLLoadActionClear;
    }
    else 
    {
        m_MtlPassDescriptor.depthAttachment = nil;
    }
    
    m_MtlRenderCommandEncoder = [m_MtlCommandBuffer renderCommandEncoderWithDescriptor: m_MtlPassDescriptor];
}

void MtlCommandBuffer::SetGraphicsPipeline(AlcPipelineState* state)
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
    [m_MtlRenderCommandEncoder setCullMode:(m_CurrentPipelineState->m_CullMode)];
    [m_MtlRenderCommandEncoder setFrontFacingWinding:(m_CurrentPipelineState->m_Winding)];

    // Set static samplers
    for (int i = 0; i < m_CurrentPipelineState->m_StaticSamplers.size(); i++)
    {
        AlcShaderStage& stages = m_CurrentPipelineState->m_StaticSamplers[i].first;
        id<MTLSamplerState> mtlSampler = m_CurrentPipelineState->m_StaticSamplers[i].second;

        if (stages & AlcShaderStage::Vertex)
        {
            [m_MtlRenderCommandEncoder setVertexSamplerState:mtlSampler atIndex:i];
        }

        if (stages & AlcShaderStage::Pixel)
        {
            [m_MtlRenderCommandEncoder setFragmentSamplerState:mtlSampler atIndex:i];
        }
    }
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

void MtlCommandBuffer::BindDynamicBuffer(int slot, size_t size, const void* buffer)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size() && "No such slot.");
    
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
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size() && "No such slot.");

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

void MtlCommandBuffer::BindTexture(int slot, AlcTextureView* texture)
{
    assert(slot < m_CurrentPipelineState->m_BindingLayout.size() && "No such slot.");

    MtlTextureView* mtlTexture = static_cast<MtlTextureView*>(texture);
    
    AlcBindingDesc& binding = m_CurrentPipelineState->m_BindingLayout.at(slot);
    if (binding.stages & AlcShaderStage::Vertex)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setVertexTexture:(mtlTexture->view) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Pixel)
    {
        assert(m_MtlRenderCommandEncoder);
        [m_MtlRenderCommandEncoder setFragmentTexture:(mtlTexture->view) atIndex:(binding.shaderRegister)];
    }

    if (binding.stages & AlcShaderStage::Compute)
    {
        assert(m_MtlComputeCommandEncoder);
        [m_MtlComputeCommandEncoder setTexture:(mtlTexture->view) atIndex:(binding.shaderRegister)];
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
    [m_MtlRenderCommandEncoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:indexCount indexType:MTLIndexTypeUInt32 indexBuffer:m_BoundIndexBuffer->m_MtlBuffer indexBufferOffset:0];
}

void MtlCommandBuffer::Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ)
{
    assert(m_MtlComputeCommandEncoder);
    [m_MtlComputeCommandEncoder dispatchThreadgroups:MTLSizeMake(threadGroupCountX,threadGroupCountY,threadGroupCountZ) threadsPerThreadgroup:MTLSizeMake(8,8,1)];
}

void MtlCommandBuffer::TransitionResource(AlcTexture* texture, AlcResourceState before, AlcResourceState after)
{
}

MtlGraphicsDevice::MtlGraphicsDevice()
{
}

void MtlGraphicsDevice::Initialize(void* platformWindow)
{
    window = (NSWindow*)platformWindow;
    view = window.contentView;

    NSError* error;
    NSRect frame = [window.contentView frame];
    float scale = [window backingScaleFactor];

    device = MTLCreateSystemDefaultDevice();

    metalLayer = [CAMetalLayer layer];
    metalLayer.device = device;
    metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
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
    samplerDesc.sAddressMode = MTLSamplerAddressModeRepeat;
    samplerDesc.tAddressMode = MTLSamplerAddressModeRepeat;
    samplerDesc.lodMinClamp = 0.0f;
    samplerDesc.lodMaxClamp = FLT_MAX;
    samplerDesc.maxAnisotropy = 4;
    sampler = [device newSamplerStateWithDescriptor:samplerDesc];


    frameBoundarySemaphore = dispatch_semaphore_create(kMaxInflightBuffers);
    frameIndex = 0;

#ifdef IMGUI_IMPL
    ImGui_ImplOSX_Init(view);
    ImGui_ImplMetal_Init(device);
#endif
}

void MtlGraphicsDevice::Resize(unsigned int width, unsigned int height)
{
    WaitIdle();
    metalLayer.drawableSize = CGSizeMake((float)width, (float)height);
}

void MtlGraphicsDevice::WaitIdle()
{
}

int MtlGraphicsDevice::BeginFrame()
{
    dispatch_semaphore_wait(frameBoundarySemaphore, DISPATCH_TIME_FOREVER);
    frameIndex = (frameIndex + 1) % kMaxInflightBuffers;

    drawable = [metalLayer nextDrawable];
    currentBackbuffer.texture = [drawable texture];
    currentBackbufferView.view = [drawable texture];

#ifdef IMGUI_IMPL
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)drawable.texture.width, (float)drawable.texture.height);

    //MTLRenderPassDescriptor* passDescriptor = [MTLRenderPassDescriptor new];
    MTLRenderPassDescriptor* passDescriptor = [[MTLRenderPassDescriptor alloc] init];
    passDescriptor.colorAttachments[0].texture = currentBackbuffer.texture;
    passDescriptor.colorAttachments[0].loadAction = MTLLoadActionLoad;
    ImGui_ImplMetal_NewFrame(passDescriptor);
    ImGui_ImplOSX_NewFrame(view);
#endif

    return frameIndex;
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
#ifdef IMGUI_IMPL
            if (i == count - 1)
            {
                ImGui_ImplMetal_RenderDrawData(ImGui::GetDrawData(), commandBuffer, renderEncoder);
            }
#endif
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
                g_CompletedFenceValue++;
            }];
        }
        [commandBuffer commit];
    }
    g_CurrentFenceValue++;
    m_UsedCommandLists = 0;
}

AlcCommandBuffer* MtlGraphicsDevice::BeginCommandList()
{
    if (m_UsedCommandLists >= m_CommandLists.size())
    {
        m_CommandLists.emplace_back(std::make_unique<MtlCommandBuffer>());
    }
    m_CommandLists[m_UsedCommandLists]->m_MtlCommandBuffer = [commandQueue commandBuffer];
    return static_cast<AlcCommandBuffer*>(m_CommandLists[m_UsedCommandLists++].get());
}

AlcPipelineState* MtlGraphicsDevice::CreateGraphicsPipelineState(const AlcGraphicsPipelineDesc& desc)
{
    MtlPipelineState* out = new MtlPipelineState(desc, device);
    return out;
}

AlcPipelineState* MtlGraphicsDevice::CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader)
{
    MtlPipelineState* out = new MtlPipelineState(bindingLayout, computeShader, device);
    return out;
}

AlcBuffer* MtlGraphicsDevice::CreateBuffer(const AlcBufferDesc& desc)
{
    MtlBuffer* out = new MtlBuffer(desc, device);
    return out;
}

AlcTexture* MtlGraphicsDevice::CreateTexture(const AlcTextureDesc& desc)
{
    MtlTexture* out = new MtlTexture(desc, device);
    return out;
}

AlcTextureView* MtlGraphicsDevice::CreateTextureView(const AlcTextureViewDesc& desc, AlcTexture* texture)
{
    MtlTextureView* out = new MtlTextureView(desc, static_cast<MtlTexture*>(texture), device);
    return out;
}

void MtlGraphicsDevice::CopyToTexture(AlcTexture* dest, AlcTextureData* data, uint32_t numSubresource)
{
    MtlTexture* destTexture = (MtlTexture*)dest;
    
    AlcTextureDesc desc = dest->GetDesc();
    id<MTLTexture> stagingTexture;

    MTLTextureDescriptor* textureDesc = [[MTLTextureDescriptor alloc] init];
        switch (desc.type)
    {
    case AlcTextureDesc::TextureType1D:
        if (desc.arraySize <= 1)
            textureDesc.textureType = MTLTextureType1D;
        else
            textureDesc.textureType = MTLTextureType1DArray;
        break;

    case AlcTextureDesc::TextureType2D:
        if (desc.arraySize <= 1)
            textureDesc.textureType = MTLTextureType2D;
        else
            textureDesc.textureType = MTLTextureType2DArray;
        break;

    case AlcTextureDesc::TextureType3D:
        textureDesc.textureType = MTLTextureType3D;
        break;

    }
    textureDesc.pixelFormat = s_MTLPixelFormatMap[static_cast<uint32_t>(desc.pixelFormat)];
    textureDesc.width = desc.width;
    textureDesc.height = desc.height;
    textureDesc.depth = desc.depth;
    textureDesc.arrayLength = desc.arraySize;
    textureDesc.sampleCount = desc.sampleCount;
    textureDesc.mipmapLevelCount = desc.mipmapLevelCount;

    MTLTextureUsage usage = 0;
    if (desc.usage & AlcTextureUsage::ShaderRead)
        usage |= MTLTextureUsageShaderRead;
    if (desc.usage & AlcTextureUsage::ShaderWrite)
        usage |= MTLTextureUsageShaderWrite;
    if (desc.usage & AlcTextureUsage::RenderTarget || desc.usage & AlcTextureUsage::DepthStencil)
        usage |= MTLTextureUsageRenderTarget;
    
    textureDesc.usage = usage;
    textureDesc.storageMode = MTLStorageModeShared;

    stagingTexture = [device newTextureWithDescriptor:textureDesc];

    NSUInteger width = desc.width;
    NSUInteger height = desc.width;

    for (int i = 0; i < numSubresource; i++)
    {
        int mip = i % desc.mipmapLevelCount;
        int slice = i / desc.mipmapLevelCount;
        int mipReduction = pow(2,mip);

        AlcTextureData& subresource = data[i];
        if (subresource.pData)
        {
            MTLRegion region = MTLRegionMake2D(0, 0, width / mipReduction, height / mipReduction);
            [stagingTexture replaceRegion:region 
                mipmapLevel:mip 
                slice:slice 
                withBytes:subresource.pData 
                bytesPerRow:subresource.rowPitch 
                bytesPerImage:subresource.slicePitch
            ];
        }
    }
    

    id<MTLCommandBuffer> cb = [commandQueue commandBuffer];
    id<MTLBlitCommandEncoder> bce = [cb blitCommandEncoder];

    [bce copyFromTexture:stagingTexture toTexture:destTexture->texture];

    [bce endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
    [stagingTexture release];
}

AlcTexture* MtlGraphicsDevice::GetCurrentBackbuffer()
{
    return &currentBackbuffer;
}

AlcTextureView* MtlGraphicsDevice::GetCurrentBackbufferView()
{
    return &currentBackbufferView;
}

AlcGraphicsDevice* MakeGraphicsDevice()
{
    return new MtlGraphicsDevice;
}
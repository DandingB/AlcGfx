#pragma once
#include <memory>
#include <vector>
#include <string>
#include <fstream>
#include <iterator>
#include <cassert>
#include <float.h>

class AlcShader;

enum class AlcPixelFormat
{
    Unknown                 = 0,
    R32G32B32A32_Float      = 1,
    R16G16B16A16_Float      = 2,
    R10G10B10A2_UNORM       = 3,
    R8G8B8A8_UNORM          = 4,
    R8G8B8A8_UNORM_SRGB     = 5,
    D32_Float               = 6,
    BC1_UNORM               = 7,
    BC1_UNORM_SRGB          = 8,
    BC2_UNORM               = 9,
    BC2_UNORM_SRGB          = 10,
    BC3_UNORM               = 11,
    BC3_UNORM_SRGB          = 12,
    
};

enum AlcFormat
{
    Unknownf    = 0,
    Float       = 1,
    Float2      = 2,
    Float3      = 3,
    Float4      = 4,

    Int         = 5,
    Int2        = 6,
    Int3        = 7,
    Int4        = 8,
};

enum class AlcCpuAccess 
{
    Private = 0,            // The data can only be accessed by the GPU
    Shared = 1,             // The data can be accessed by the GPU and CPU
};

enum class AlcBindingType
{
    Texture,
    Buffer,
    Sampler,
};

enum class AlcShaderStage
{
    Vertex = 1 << 0,
    Pixel = 1 << 1,
    Compute = 1 << 2,
    Hull = 1 << 3,
    Domain = 1 << 4,
};


struct AlcElement
{
    std::string semanticName;
    AlcFormat   format;
};

typedef std::vector<AlcElement> AlcInputLayout;

struct AlcSampler
{
    enum Filter {
        Nearest = 0,
        Linear,
    };

    enum AddressMode {
        Wrap = 0,       // Repeat
        Mirror,     // MirrorRepeat
        Clamp,      // Clamp to edge
        Border,     // BorderColor
        MirrorOnce, // MirrorClampToEdge
    };

    enum BorderColor {
        TransparentBlack = 0,
        OpaqueBlack,
        OpaqueWhite,
    };

    enum CompareFunc {
        Never = 0, Less,
        Equal, LessEqual,
        Greater, NotEqual,
        GreaterEqual, Always,
    };

    Filter      minFilter           = Linear;
    Filter      magFilter           = Linear;
    Filter      mipFilter           = Linear;
    AddressMode addressModeU        = Wrap;
    AddressMode addressModeV        = Wrap;
    AddressMode addressModeW        = Wrap;
    float       mipLODBias          = 0.0;
    uint32_t    maxAnisotropy       = 1;
    CompareFunc compareFunction     = Never;
    BorderColor borderColor         = TransparentBlack;
    float       minLOD              = 0.0;
    float       maxLOD              = FLT_MAX;
    AlcShaderStage stages           = AlcShaderStage::Pixel;
};

enum AlcTextureUsage 
{
    ShaderRead   = 1 << 0,
    ShaderWrite  = 1 << 1,
    RenderTarget = 1 << 2,
    DepthStencil = 1 << 3,
};

struct AlcTextureDesc
{
    enum TextureType {
        TextureType1D,
        TextureType2D,
        TextureType3D,
    };
    
    TextureType     type;
    AlcPixelFormat  pixelFormat;
    uint32_t        width;
    uint32_t        height;
    uint32_t        depth;
    uint32_t        arraySize;
    uint32_t        sampleCount;
    uint32_t        mipmapLevelCount;
    AlcTextureUsage usage;
    AlcCpuAccess    access;
};

struct AlcTextureViewDesc
{
    enum ViewType {
        TextureViewType1D,
        TextureViewType2D,
        TextureViewType2DMultisample,
        TextureViewTypeCube,
        TextureViewType3D,

        TextureViewType1DArray,
        TextureViewType2DArray,
        TextureViewType2DMultisampleArray,
        TextureViewTypeCubeArray,
    };

    ViewType        viewType;
    AlcPixelFormat  pixelFormat;

    uint32_t        baseMipLevel;
    uint32_t        mipCount;

	uint32_t        baseArrayLayer;
    uint32_t        arraySize;
};



enum class AlcBufferUsage
{
	ShaderRead  = 1 << 0,
	ShaderWrite = 1 << 1,
	Uniform     = 1 << 2,
};

struct AlcBufferDesc
{
    uint32_t        size;
	AlcBufferUsage  usage;
    AlcCpuAccess    cpu_access;
};

enum class AlcBindingUsage
{
    ShaderRead,
    ShaderWrite,
    Uniform,
};

struct AlcBindingDesc
{
    AlcBindingType    type;
	AlcBindingUsage   usage;
    AlcShaderStage    stages;
    uint32_t          shaderRegister;
};

// The index of the element is the slot of the binding
typedef std::vector<AlcBindingDesc> AlcBindingLayout;

enum class AlcResourceState
{
    Common,
    ShaderRead,
    ShaderWrite,
    RenderTarget,
    Present,
};

struct AlcTextureData
{
    void* pData;
    uint32_t rowPitch;
    uint32_t slicePitch;
};

enum class AlcBlend
{
    Zero,
    One,
    SourceColor,
	InverseSourceColor,
	SourceAlpha,
	InverseSourceAlpha,
	DestinationColor,
	InverseDestinationColor,
	DestinationAlpha,
	InverseDestinationAlpha,
	//BlendFactor,
	//InverseBlendFactor,
	//SourceAlphaSaturate,
};

enum class AlcBlendOp
{
    Add,
    Subtract,
    ReverseSubtract,
    Min,
    Max,
};

enum class AlcFrontFace
{
    Clockwise,
    CounterClockwise,
};

enum class AlcCullMode
{
    None,
    Front,
    Back,
};

struct AlcRenderTargetDesc
{
    AlcPixelFormat format;
	bool           blendEnable;
	AlcBlend       srcBlend;
	AlcBlend       destBlend;
	AlcBlendOp     blendOp;
	AlcBlend       srcBlendAlpha;
	AlcBlend       destBlendAlpha;
	AlcBlendOp     blendOpAlpha;
};

typedef std::vector<AlcRenderTargetDesc> AlcRenderTargets;
typedef std::vector<AlcSampler>          AlcSamplerList;

struct AlcGraphicsPipelineDesc
{
    AlcInputLayout   inputLayout;
    AlcBindingLayout bindingLayout;
	AlcFrontFace     windingOrder;
	AlcCullMode      cullMode;
    AlcSamplerList   staticSamplers;
    AlcRenderTargets renderTargets;
    bool             depthStencil;

    AlcShader*       vertexShader;
    AlcShader*       pixelShader;
};

class AlcShader
{
public:
    AlcShader(std::string path)
    {
        std::ifstream input(path, std::ios::binary);
        m_Bytes = std::vector<char>((std::istreambuf_iterator<char>(input)), (std::istreambuf_iterator<char>()));
        input.close();
    }
    void* GetData() { return m_Bytes.data(); }
    size_t GetSizeBytes() { return m_Bytes.size(); }

private:
    std::vector<char> m_Bytes;
};


class AlcBuffer
{
public:
    virtual ~AlcBuffer() = default;
    virtual void* Data() = 0;

    size_t GetBufferSize() { return m_Size; }

protected:
	AlcBufferDesc m_Desc;   
    size_t        m_Size;
};


class AlcTextureView
{
public:
    virtual ~AlcTextureView() = default;
	AlcTextureViewDesc& GetDesc() { return m_Desc; }
	AlcTextureDesc& GetTexDesc() { return m_TexDesc; }

protected:
	AlcTextureViewDesc m_Desc;
	AlcTextureDesc m_TexDesc;
};


class AlcTexture
{
public:
    virtual ~AlcTexture() = default;
    AlcTextureDesc& GetDesc() { return m_Desc; }

protected:
    AlcTextureDesc m_Desc;
};


class AlcPipelineState
{
public:
    AlcBindingLayout m_BindingLayout;
};

class AlcCommandBuffer 
{
public:
    struct RenderPassOptions {
        AlcTextureView* colorAttachment[8];
        AlcTextureView* depthAttachment;
        bool        clear;
    };

public:
    virtual void BeginRenderPass(RenderPassOptions& options) = 0;
    virtual void SetGraphicsPipeline(AlcPipelineState* state) = 0;
    virtual void SetComputePipeline(AlcPipelineState* state) = 0;
    virtual void BindDynamicBuffer(int slot, size_t sizeInBytes, const void* bufferData) = 0;
    virtual void BindBuffer(int slot, AlcBuffer* buffer) = 0;
    virtual void BindTexture(int slot, AlcTextureView* texture) = 0;
    virtual void BindVertexBuffer(AlcBuffer* buffer) = 0;
    virtual void BindIndexBuffer(AlcBuffer* buffer) = 0;
    virtual void Draw(size_t vertexCount) = 0;
    virtual void DrawIndexed(size_t indexCount) = 0;
    virtual void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ) = 0;
    virtual void TransitionResource(AlcTexture* texture, AlcResourceState before, AlcResourceState after) = 0;
};


class AlcGraphicsDevice 
{
public:
    virtual ~AlcGraphicsDevice() = default;
    
    virtual void Initialize(void* platformWindow) = 0;
    virtual int  BeginFrame() = 0;
    virtual void SubmitFrame(AlcCommandBuffer** commands, size_t count) = 0;
    virtual void Resize(unsigned int width, unsigned int height) = 0;
    virtual void WaitIdle() = 0;

    virtual AlcCommandBuffer* BeginCommandList() = 0;

    virtual AlcPipelineState* CreateGraphicsPipelineState(const AlcGraphicsPipelineDesc& desc) = 0;
    virtual AlcPipelineState* CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader) = 0;
    virtual AlcBuffer*        CreateBuffer(const AlcBufferDesc& desc) = 0;
    virtual AlcTexture*       CreateTexture(const AlcTextureDesc& desc) = 0;
    virtual AlcTextureView*   CreateTextureView(const AlcTextureViewDesc& desc, AlcTexture* texture) = 0;

    // Function to copy data to a private texture
    virtual void CopyToTexture(AlcTexture* dest, AlcTextureData* data, uint32_t numSubresources) = 0;

    virtual AlcTexture* GetCurrentBackbuffer() = 0;
    virtual AlcTextureView* GetCurrentBackbufferView() = 0;
};


static uint64_t g_CurrentFrameNumber = 0;

AlcGraphicsDevice* MakeGraphicsDevice();


inline size_t BytesPerRow(AlcPixelFormat fmt, uint32_t width)
{
    if (width == 0) return 0;

    switch (fmt)
    {
    case AlcPixelFormat::R8G8B8A8_UNORM:
    case AlcPixelFormat::R8G8B8A8_UNORM_SRGB:
        return static_cast<std::size_t>(width) * 4u;
    case AlcPixelFormat::R32G32B32A32_Float:
        return static_cast<std::size_t>(width) * 16u;
    case AlcPixelFormat::D32_Float:
        return static_cast<std::size_t>(width) * 4u;

    case AlcPixelFormat::BC1_UNORM:
    case AlcPixelFormat::BC1_UNORM_SRGB:
    {
        std::uint32_t blocksX = (width + 3u) / 4u;
        return static_cast<std::size_t>(blocksX) * 8u;
    }
    case AlcPixelFormat::BC2_UNORM:
    case AlcPixelFormat::BC2_UNORM_SRGB:
    case AlcPixelFormat::BC3_UNORM:
    case AlcPixelFormat::BC3_UNORM_SRGB:
    {
        std::uint32_t blocksX = (width + 3u) / 4u;
        return static_cast<std::size_t>(blocksX) * 16u;
    }

    default:
        throw std::invalid_argument("Unknown pixel format");
    }
}


inline AlcShaderStage operator|(AlcShaderStage a, AlcShaderStage b)
{
    return static_cast<AlcShaderStage>(static_cast<int>(a) | static_cast<int>(b));
}

inline bool operator&(AlcShaderStage a, AlcShaderStage b)
{
    return static_cast<bool>(static_cast<int>(a) & static_cast<int>(b));
}

inline AlcTextureUsage operator|(AlcTextureUsage a, AlcTextureUsage b)
{
    return static_cast<AlcTextureUsage>(static_cast<int>(a) | static_cast<int>(b));
}

inline bool operator&(AlcTextureUsage a, AlcTextureUsage b)
{
    return static_cast<bool>(static_cast<int>(a) & static_cast<int>(b));
}

inline AlcBufferUsage operator|(AlcBufferUsage a, AlcBufferUsage b)
{
    return static_cast<AlcBufferUsage>(static_cast<int>(a) | static_cast<int>(b));
}

inline bool operator&(AlcBufferUsage a, AlcBufferUsage b)
{
    return static_cast<bool>(static_cast<int>(a) & static_cast<int>(b));
}
#include <memory>
#include <vector>
#include <string>

enum AlcPixelFormat
{
    R8G8B8A8_UNORM,
    R8G8B8A8_UNORM_SRGB,
    R32G32B32A32_Float,
    D32_Float,
};

enum AlcFormat
{
    Unknownf = 0,
    Float = 1,
    Float2 = 2,
    Float3 = 3,
    Float4 = 4
};

enum AlcAccess 
{
    Private,            // The data can only be accessed by the GPU
    Shared,             // The data can be accessed by the GPU and CPU
};

struct AlcElement
{
    std::string semanticName;
    AlcFormat   format;
};

typedef std::vector<AlcElement> AlcInputLayout;

enum AlcTextureUsage {
    ShaderRead =    1 << 0,
    ShaderWrite =   1 << 1,
    RenderTarget =  1 << 2,
    DepthStencil =  1 << 3,
};

struct AlcTextureDesc
{
    enum TextureType {
        TextureType2D,
        TextureType2DArray,
        TextureType2DMultisample,
        TextureTypeCube,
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
    AlcAccess       access;
};

inline AlcTextureUsage operator|(AlcTextureUsage a, AlcTextureUsage b)
{
    return static_cast<AlcTextureUsage>(static_cast<int>(a) | static_cast<int>(b));
}

inline bool operator&(AlcTextureUsage a, AlcTextureUsage b)
{
    return static_cast<bool>(static_cast<int>(a) & static_cast<int>(b));
}

struct AlcBufferDesc
{
    uint32_t    size;
    AlcAccess   access;
};

enum class AlcResourceType 
{
    Texture,
    Buffer,
    Sampler,
};

enum class AlcResourceAccess
{
    Read,
    ReadWrite,
};


enum class AlcShaderStage : uint32_t
{
    Vertex  = 1 << 0,
    Pixel   = 1 << 1,
    Compute = 1 << 2,
};

inline AlcShaderStage operator|(AlcShaderStage a, AlcShaderStage b)
{
    return static_cast<AlcShaderStage>(static_cast<int>(a) | static_cast<int>(b));
}

inline bool operator&(AlcShaderStage a, AlcShaderStage b)
{
    return static_cast<bool>(static_cast<int>(a) & static_cast<int>(b));
}

struct AlcBindingDesc
{
    AlcResourceType   type;
    AlcResourceAccess access;
    AlcShaderStage    stages;
    uint32_t          shaderRegister;
};

// The index of the element is the slot of the binding
typedef std::vector<AlcBindingDesc> AlcBindingLayout;


class AlcShader
{
public:
    virtual ~AlcShader() = default;
};

class AlcTexture
{
protected:
    AlcTextureDesc m_Descriptor;

public:
    virtual ~AlcTexture() = default;
    AlcTextureDesc GetDescriptor() { return m_Descriptor; }
};

class AlcBuffer
{
public:
    virtual ~AlcBuffer() = default;
    virtual void* Data() = 0;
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
        AlcTexture* colorAttachment[8];
        AlcTexture* depthAttachment;
        bool        clear;
    };

public:
    virtual void BeginRenderPass(RenderPassOptions& options) = 0;

    virtual void SetRenderPipeline(AlcPipelineState* state) = 0;
    virtual void SetComputePipeline(AlcPipelineState* state) = 0;

    virtual void BindDynamicBuffer(int slot, void* buffer, size_t size) = 0;
    virtual void BindBuffer(int slot, AlcBuffer* buffer) = 0;
    virtual void BindTexture(int slot, AlcTexture* texture) = 0;
    virtual void BindVertexBuffer(AlcBuffer* buffer) = 0;
    virtual void BindIndexBuffer(AlcBuffer* buffer) = 0;
    virtual void Draw(size_t vertexCount) = 0;
    virtual void DrawIndexed(size_t indexCount) = 0;

    virtual void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ) = 0;
};

class AlcGraphicsDevice 
{
public:
    virtual void Initialize(void* platformWindow) = 0;
    virtual void Shutdown() = 0;

    virtual uint8_t BeginFrame() = 0;
    virtual void    SubmitFrame(AlcCommandBuffer** commands, size_t count) = 0;

    virtual void Resize(float width, float height) = 0;

    virtual AlcCommandBuffer* BeginCommandList() = 0;

    virtual AlcCommandBuffer* CreateCommandBuffer() = 0;
    virtual AlcPipelineState* CreateGraphicsPipelineState(AlcInputLayout inputLayout, AlcBindingLayout bindingLayout, AlcShader* vertexShader, AlcShader* pixelShader) = 0;
    virtual AlcPipelineState* CreateComputePipelineState(AlcBindingLayout bindingLayout, AlcShader* computeShader) = 0;
    virtual AlcBuffer*        CreateBuffer(AlcBufferDesc desc) = 0;
    virtual AlcTexture*       CreateTexture(AlcTextureDesc* desc) = 0;
    virtual AlcShader*        CreateShader(std::wstring filepath, std::string entry) = 0;

    // Function to copy data to a private texture
    virtual void CopyToTexture(AlcTexture* dest, void* bytes) = 0;

    virtual AlcTexture* GetCurrentBackbuffer() = 0;
};

AlcGraphicsDevice* MakeGraphicsDevice();
#include "Application.h"
#include "platform/Platform.h"
#include "graphics/GfxBase.h"
#include <cstdio>
#include <simd/simd.h>
#include "bmp.h"

#include "math.h"


struct Vertex {
    struct {
        float x, y, z;
    } pos; 
    struct {
        float x, y;
    } texcoords;
};





Vertex vertices[] = {
    // Front face (0–3)
    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}}, // 0
    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}}, // 1
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f}}, // 2
    {{-0.5f,  0.5f,  0.5f}, {0.0f, 1.0f}}, // 3

    // Back face (4–7)
    {{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // 4
    {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // 5
    {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}}, // 6
    {{ 0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}}, // 7

    // Top face (8–11)
    {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.0f}}, // 8
    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}}, // 9
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}}, // 10
    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}}, // 11

    // Bottom face (12–15)
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // 12
    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // 13
    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 1.0f}}, // 14
    {{-0.5f, -0.5f,  0.5f}, {0.0f, 1.0f}}, // 15

    // Left face (16–19)
    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // 16
    {{-0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}}, // 17
    {{-0.5f,  0.5f,  0.5f}, {1.0f, 1.0f}}, // 18
    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}}, // 19

    // Right face (20–23)
    {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}}, // 20
    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // 21
    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}}, // 22
    {{ 0.5f,  0.5f,  0.5f}, {0.0f, 1.0f}}, // 23
};

uint16_t indices[] = {
    // Front
    0, 1, 2,
    2, 3, 0,

    // Back
    4, 5, 6,
    6, 7, 4,

    // Top
    8,  9, 10,
    10, 11, 8,

    // Bottom
    12, 13, 14,
    14, 15, 12,

    // Left
    16, 17, 18,
    18, 19, 16,

    // Right
    20, 21, 22,
    22, 23, 20
};




float g_Time = 0.f;

class GameApp : public Application
{
    AlcGraphicsDevice* device;

    AlcTexture* depthBuffer;

    AlcPipelineState* pipelineState;
    AlcBuffer* vertexBuffer;
    AlcBuffer* indexBuffer;
    AlcTexture* texture1;

    AlcPipelineState* computePipelineState;
    AlcBuffer*  computeBuffer;
    AlcTexture* texture2;

public:
    GameApp()
    {
        
    }

    void Initialize() override
    {
        device = MakeGraphicsDevice();

        device->Initialize(Platform::GetPlatformWindow());

        AlcInputLayout inputLayout = 
        {
            { "POSITION", Float3 },
            { "TEXCOORD", Float2 },
        };

        AlcBindingLayout bindingLayout = 
        {
            { AlcResourceType::Buffer, AlcShaderStage::Vertex, 0 },
            { AlcResourceType::Texture, AlcShaderStage::Pixel, 0 },
        };

        AlcBindingLayout computeBindingLayout = 
        {
            { AlcResourceType::Texture, AlcShaderStage::Compute, 0 },
            { AlcResourceType::Buffer, AlcShaderStage::Compute, 0 },
        };

        pipelineState = device->CreateGraphicsPipelineState(inputLayout, bindingLayout);
        
        vertexBuffer = device->CreateBuffer({sizeof(vertices), Shared});
        indexBuffer = device->CreateBuffer({sizeof(indices), Shared});
        memcpy(vertexBuffer->Data(), vertices, sizeof(vertices));
        memcpy(indexBuffer->Data(), indices, sizeof(indices));

        computePipelineState = device->CreateComputePipelineState(computeBindingLayout);

        computeBuffer = device->CreateBuffer({sizeof(float)*1, Shared});

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::D32_Float;
            desc.width = Platform::GetScreenWidth();
            desc.height = Platform::GetScreenHeight();
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::RenderTarget;
            desc.access = Private;
            depthBuffer = device->CreateTexture(&desc);
        }

        {
            ImageRGBA8 img;
            if (!load_bmp_rgba("texture1.bmp", &img)) 
            {
                fprintf(stderr, "Failed to load image.\n");
                return;
            }

            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM_SRGB;
            desc.width = img.width;
            desc.height = img.height;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::ShaderRead;
            desc.access = Private;
            texture1 = device->CreateTexture(&desc);

            device->CopyToTexture(texture1, img.pixels);
            
            free_image(&img);
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            desc.width = 512;
            desc.height = 512;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::ShaderRead | AlcTextureUsage::ShaderWrite;
            desc.access = Private;
            texture2 = device->CreateTexture(&desc);
        }
    }

    void OnUpdate() override
    {   
        device->BeginFrame();

        memcpy(computeBuffer->Data(), &g_Time, sizeof(float));

        AlcCommandBuffer* cmdBuffer1 = device->BeginCommandList();
        {
            cmdBuffer1->SetComputePipeline(computePipelineState);
            cmdBuffer1->BindTexture(0, texture2);
            cmdBuffer1->BindBuffer(1, computeBuffer);
            cmdBuffer1->Dispatch(512,512,1);
        }

        AlcCommandBuffer* cmdBuffer2 = device->BeginCommandList();
        {
            AlcCommandBuffer::RenderPassOptions options = {
                {device->GetCurrentBackbuffer(),0,0,0,0,0,0,0},
                depthBuffer, 
                true
            };
            cmdBuffer2->BeginRenderPass(options);

            alc::mat4 translationMatrix = alc::translate({0, 0,-1.0});

            float angleInDegrees = g_Time/2.f * 45.f;
            float angleInRadians = angleInDegrees * M_PI / 180.0f;
            alc::mat4 rotationMatrix = alc::rotateX(angleInRadians);

            alc::mat4 modelMatrix = translationMatrix * rotationMatrix;

            alc::vec3 R = alc::vec3({1, 0, 0}); // Unit-Right
            alc::vec3 U = alc::vec3({0, 1, 0}); // Unit-Up
            alc::vec3 F = alc::vec3({0, 0,-1}); // Unit-Forward
            alc::vec3 P = alc::vec3({0, 0, 1}); // Camera Position in World Space

            alc::mat4 viewMatrix = alc::mat4::from_rows({R.x, R.y, R.z, dot(-R, P)},
                                            {U.x, U.y, U.z, dot(-U, P)},
                                            {-F.x,-F.y,-F.z, dot( F, P)},
                                            {0, 0, 0, 1});

            float aspectRatio = (Platform::GetScreenWidth() / Platform::GetScreenHeight());
            float fov = 90 * (M_PI / 180.0f);
            float nearZ = 0.1f;
            float farZ = 100.0f;

            alc::mat4 perspectiveMatrix = alc::perspective(fov, aspectRatio, nearZ, farZ);

            struct TransformationData {
                alc::mat4 modelMatrix;
                alc::mat4 viewMatrix;
                alc::mat4 perspectiveMatrix;
            } transformationData = { modelMatrix, viewMatrix, perspectiveMatrix };
                
            cmdBuffer2->SetRenderPipeline(pipelineState);
            cmdBuffer2->BindVertexBuffer(vertexBuffer);
            cmdBuffer2->BindIndexBuffer(indexBuffer);

            cmdBuffer2->BindDynamicBuffer(0, &transformationData, sizeof(TransformationData));
            cmdBuffer2->BindTexture(1, texture2);
            cmdBuffer2->DrawIndexed(sizeof(indices) / sizeof(uint16_t));
        }

        AlcCommandBuffer* cmdToSubmit[] = {cmdBuffer1,cmdBuffer2};
        device->SubmitFrame(cmdToSubmit, 2);

        g_Time += 0.01;
    }

    void OnResize(float width, float height) override
    {
        device->Resize(width, height);

        if (depthBuffer) 
        {
            delete depthBuffer;
            depthBuffer = nullptr;
        }

        AlcTextureDesc desc;
        desc.type = AlcTextureDesc::TextureType2D;
        desc.pixelFormat = AlcPixelFormat::D32_Float;
        desc.width = width;
        desc.height = height;
        desc.depth = 1;
        desc.arraySize = 1;
        desc.sampleCount = 1;
        desc.mipmapLevelCount = 1;
        desc.usage = AlcTextureUsage::RenderTarget;
        desc.access = Private;
        depthBuffer = device->CreateTexture(&desc);
    }
};

int main(int argc, char** argv) 
{
    GameApp app;
    Platform::Run(app);
    return 0;
}
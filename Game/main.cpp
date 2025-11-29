#include "application/Application.h"
#include "platform/Platform.h"
#include "graphics/GfxApiBase.h"
#include "input/InputManager.h"
#include "math/math.h"
#include "system/FileSystem.h"

#define M_PI 3.14159

#include "bmp.h"
#include "dds.h"

#include "Camera.h"

#ifdef _WIN32
#include <Windows.h>
#include <pix3.h>
#endif



struct Vertex {
    struct {
        float x, y, z;
    } pos; 
    struct {
        float x, y;
    } texcoords;
};

struct Vertex2D {
    struct {
        float x, y;
    } pos; 
    struct {
        float x, y;
    } texcoords;
};
//
//
//
//
//Vertex vertices[] = {
//    // Front face (0–3)
//    {{-0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}}, // 0
//    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}}, // 1
//    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 1.0f}}, // 2
//    {{-0.5f,  0.5f,  0.5f}, {0.0f, 1.0f}}, // 3
//
//    // Back face (4–7)
//    {{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // 4
//    {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // 5
//    {{-0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}}, // 6
//    {{ 0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}}, // 7
//
//    // Top face (8–11)
//    {{-0.5f,  0.5f,  0.5f}, {0.0f, 0.0f}}, // 8
//    {{ 0.5f,  0.5f,  0.5f}, {1.0f, 0.0f}}, // 9
//    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}}, // 10
//    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}}, // 11
//
//    // Bottom face (12–15)
//    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // 12
//    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // 13
//    {{ 0.5f, -0.5f,  0.5f}, {1.0f, 1.0f}}, // 14
//    {{-0.5f, -0.5f,  0.5f}, {0.0f, 1.0f}}, // 15
//
//    // Left face (16–19)
//    {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}}, // 16
//    {{-0.5f, -0.5f,  0.5f}, {1.0f, 0.0f}}, // 17
//    {{-0.5f,  0.5f,  0.5f}, {1.0f, 1.0f}}, // 18
//    {{-0.5f,  0.5f, -0.5f}, {0.0f, 1.0f}}, // 19
//
//    // Right face (20–23)
//    {{ 0.5f, -0.5f,  0.5f}, {0.0f, 0.0f}}, // 20
//    {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}}, // 21
//    {{ 0.5f,  0.5f, -0.5f}, {1.0f, 1.0f}}, // 22
//    {{ 0.5f,  0.5f,  0.5f}, {0.0f, 1.0f}}, // 23
//};
//
//uint32_t indices[] = {
//    // Front
//    0, 1, 2,
//    2, 3, 0,
//
//    // Back
//    4, 5, 6,
//    6, 7, 4,
//
//    // Top
//    8,  9, 10,
//    10, 11, 8,
//
//    // Bottom
//    12, 13, 14,
//    14, 15, 12,
//
//    // Left
//    16, 17, 18,
//    18, 19, 16,
//
//    // Right
//    20, 21, 22,
//    22, 23, 20
//};


Vertex2D quad[] = {

    {{-1.0, 1.0}, {0.0, 0.0}},
    {{-1.0, -3.0}, {0.0, 2.0}},
    {{3.0, 1.0}, {2.0, 0.0}},
};

float g_Time = 0.f;

class GameApp : public Application
{
    AlcGraphicsDevice* device;

    AlcTexture* depthBuffer;
    AlcTexture* gBuffer_Albedo;
    AlcTexture* gBuffer_Normal;

    AlcPipelineState* pipelineState2D;
    AlcBuffer* fullscreenQuad;

    AlcPipelineState* pipelineState;
    //AlcBuffer* vertexBuffer;
    //AlcBuffer* indexBuffer;
    AlcTexture* texture1;

    AlcPipelineState* computePipelineState;
    AlcBuffer*  computeBuffer;
    AlcTexture* texture2;

    AlcMesh* planeMesh;

    CCamera camera;

public:
    GameApp()
    {
        
    }

    void Initialize() override
    {
        device = MakeGraphicsDevice();

        device->Initialize(Platform::GetPlatformWindow());

        InputManager::Get().m_AxisMappings.AddAxisMapping("MoveForward");
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveForward", InputCode::W, 1.0);
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveForward", InputCode::S, -1.0);
        InputManager::Get().m_AxisMappings.AddAxisMapping("MoveLeftRight");
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveLeftRight", InputCode::D, 1.0);
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveLeftRight", InputCode::A, -1.0);

        InputManager::Get().m_AxisMappings.AddAxisMapping("LookX");
        InputManager::Get().m_AxisMappings.AddAxisMapping("LookY");
        InputManager::Get().m_AxisMappings.AddAxisSource("LookX", InputCode::MouseDeltaX, 0.2f);
        InputManager::Get().m_AxisMappings.AddAxisSource("LookY", InputCode::MouseDeltaY, 0.2f);

        InputManager::Get().RegisterInputComponent(&camera.inputComponent);

        camera.SetupInput();


        {
            AlcShader vs1("_BUILD/shader2DVS.shaderbin");
            AlcShader ps1("_BUILD/shader2DPS.shaderbin");

            AlcGraphicsPipelineDesc pipelineDesc = {};
            pipelineDesc.inputLayout =
            {
                { "POSITION", Float2 },
                { "TEXCOORD", Float2 },
            };
            pipelineDesc.bindingLayout =
            {
                { AlcResourceType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 0 },
                { AlcResourceType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 1 },
            };
            pipelineDesc.renderTargetFormats =
            {
                AlcPixelFormat::R8G8B8A8_UNORM,
            };
            pipelineDesc.depthStencil = false;
            pipelineDesc.vertexShader = &vs1;
            pipelineDesc.pixelShader = &ps1;

            pipelineState2D = device->CreateGraphicsPipelineState(pipelineDesc);
        }
        


        {
            AlcShader vs1("_BUILD/shaderVS.shaderbin");
            AlcShader ps1("_BUILD/shaderPS.shaderbin");

            AlcGraphicsPipelineDesc pipelineDesc = {};
            pipelineDesc.inputLayout =
            {
                { "POSITION", Float3 },
                { "TEXCOORD", Float2 },
                { "NORMAL", Float3 },
                { "TANGENT", Float3 },
            };
            pipelineDesc.bindingLayout =
            {
                { AlcResourceType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Vertex, 0 },
                { AlcResourceType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 0 },
                { AlcResourceType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 1 },
            };
            pipelineDesc.renderTargetFormats =
            {
                AlcPixelFormat::R8G8B8A8_UNORM,
                AlcPixelFormat::R16G16B16A16_Float,
            };
            pipelineDesc.depthStencil = true;
            pipelineDesc.vertexShader = &vs1;
            pipelineDesc.pixelShader = &ps1;

            pipelineState = device->CreateGraphicsPipelineState(pipelineDesc);
        }

        {
            AlcBindingLayout computeBindingLayout =
            {
                { AlcResourceType::Texture, AlcShaderAccess::ReadWrite, AlcShaderStage::Compute, 0 },
                { AlcResourceType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Compute, 0 },
            };

            AlcShader cs1("_BUILD/shadercompute.shaderbin");
            computePipelineState = device->CreateComputePipelineState(computeBindingLayout, &cs1);
        }

        fullscreenQuad = device->CreateBuffer({ sizeof(quad), Shared });
        memcpy(fullscreenQuad->Data(), quad, sizeof(quad));

        //vertexBuffer = device->CreateBuffer({ sizeof(vertices), Shared });
        //indexBuffer = device->CreateBuffer({ sizeof(indices), Shared });
        //memcpy(vertexBuffer->Data(), vertices, sizeof(vertices));
        //memcpy(indexBuffer->Data(), indices, sizeof(indices));

        computeBuffer = device->CreateBuffer({sizeof(float)*1, Shared});

        LoadMesh("./Game/plane.AlcAsset", planeMesh, device);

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
            desc.usage = AlcTextureUsage::DepthStencil;
            desc.access = Private;
            depthBuffer = device->CreateTexture(desc);
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM;
            desc.width = Platform::GetScreenWidth();
            desc.height = Platform::GetScreenHeight();
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
            desc.access = Private;
            gBuffer_Albedo = device->CreateTexture(desc);
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R16G16B16A16_Float;
            desc.width = Platform::GetScreenWidth();
            desc.height = Platform::GetScreenHeight();
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
            desc.access = Private;
            gBuffer_Normal = device->CreateTexture(desc);
        }

        {
            DDSImage img;
            std::string err;
            if (!LoadDDS("./Game/texture1BC3.dds", img, &err))
            {
                std::cerr << "Load failed: " << err << "\n";
                return;
            }

            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::BC3_UNORM;
            desc.width = img.width;
            desc.height = img.height;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = img.mipCount;
            desc.usage = AlcTextureUsage::ShaderRead;
            desc.access = Private;
            texture1 = device->CreateTexture(desc);

            uint32_t width = img.width;
            std::vector<AlcTextureData> subresources(img.mipCount);
            for (uint32_t i = 0; i < img.mipCount; i++)
            {
                subresources[i].pData = img.data.data() + img.mipOffsets[i];
                subresources[i].rowPitch = BytesPerRow(AlcPixelFormat::BC3_UNORM, width);
                subresources[i].slicePitch = subresources[i].rowPitch * (width / 4);
                width = width / 2;
            }

            device->CopyToTexture(texture1, subresources.data(), subresources.size());
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            desc.width = 32;
            desc.height = 32;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::ShaderRead | AlcTextureUsage::ShaderWrite;
            desc.access = Private;
            texture2 = device->CreateTexture(desc);
        }
    }

    void OnUpdate(float delta) override
    {   
        #ifdef _WIN32
        PIXBeginEvent(PIX_COLOR_DEFAULT, L"MainLoop");
        #endif

        InputManager::Get().Update(delta);

        int frame = device->BeginFrame();

        memcpy(computeBuffer->Data(), &g_Time, sizeof(float));

        AlcCommandBuffer* cmdBuffer1 = device->BeginCommandList();
        {
            cmdBuffer1->TransitionResource(texture2, AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);

            cmdBuffer1->SetComputePipeline(computePipelineState);
            cmdBuffer1->BindTexture(0, texture2);
            cmdBuffer1->BindBuffer(1, computeBuffer);
            cmdBuffer1->Dispatch(32,32,1);

            cmdBuffer1->TransitionResource(texture2, AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
        }

        AlcCommandBuffer* cmdBuffer2 = device->BeginCommandList();
        {
            cmdBuffer2->TransitionResource(gBuffer_Albedo, AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
            cmdBuffer2->TransitionResource(gBuffer_Normal, AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);

             AlcCommandBuffer::RenderPassOptions options = 
             {
                 { 
                     gBuffer_Albedo,
                     gBuffer_Normal,
                 },
                 depthBuffer, 
                 true
             };

            cmdBuffer2->BeginRenderPass(options);

            alc::mat4 translationMatrix = alc::translate({0, 0,-1.0});

            float angleInDegrees = g_Time/2.f * 45.f;
            float angleInRadians = angleInDegrees * M_PI / 180.0f;
            alc::mat4 rotationMatrix = alc::rotateX(90);
            alc::mat4 scaleMatrix = alc::scale(alc::vec3(0.02, 0.02, 0.02));

            alc::mat4 modelMatrix = scaleMatrix * translationMatrix * rotationMatrix;

            float aspectRatio = ((float)Platform::GetScreenWidth() / (float)Platform::GetScreenHeight());
            float fov = 90.f * (M_PI / 180.0f);
            float nearZ = 0.1f;
            float farZ = 100.0f;


            alc::mat4 perspectiveMatrix = alc::perspective(fov, aspectRatio, nearZ, farZ);

            struct TransformationData {
                alc::mat4 modelMatrix;
                alc::mat4 viewMatrix;
                alc::mat4 perspectiveMatrix;
            } transformationData = { modelMatrix, camera.GetViewMatrix(), perspectiveMatrix };
                
            cmdBuffer2->SetGraphicsPipeline(pipelineState);
            //cmdBuffer2->BindVertexBuffer(vertexBuffer);
            //cmdBuffer2->BindIndexBuffer(indexBuffer);

            cmdBuffer2->BindDynamicBuffer(0, sizeof(TransformationData), &transformationData);
            cmdBuffer2->BindTexture(1, texture1);
            cmdBuffer2->BindTexture(2, texture2);
            //for (int i = 0; i < 1000; i++)
            //cmdBuffer2->DrawIndexed(sizeof(indices) / sizeof(uint32_t));

            planeMesh->DrawMesh(cmdBuffer2);

            cmdBuffer2->TransitionResource(gBuffer_Albedo, AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
            cmdBuffer2->TransitionResource(gBuffer_Normal, AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        }

         AlcCommandBuffer* cmdBuffer3 = device->BeginCommandList();
         {
             cmdBuffer3->TransitionResource(device->GetCurrentBackbuffer(), AlcResourceState::Present, AlcResourceState::RenderTarget);

             AlcCommandBuffer::RenderPassOptions options = {
                 {device->GetCurrentBackbuffer()},
                 nullptr, 
                 true
             };
             cmdBuffer3->BeginRenderPass(options);
             cmdBuffer3->SetGraphicsPipeline(pipelineState2D);

             cmdBuffer3->BindTexture(0, gBuffer_Albedo);
             cmdBuffer3->BindTexture(1, gBuffer_Normal);
             cmdBuffer3->BindVertexBuffer(fullscreenQuad);
             cmdBuffer3->Draw(sizeof(quad) / sizeof(Vertex2D));

             cmdBuffer3->TransitionResource(device->GetCurrentBackbuffer(), AlcResourceState::RenderTarget, AlcResourceState::Present);
         }

        AlcCommandBuffer* cmdToSubmit[] = {cmdBuffer1,cmdBuffer2,cmdBuffer3};
        device->SubmitFrame(cmdToSubmit, 3);

#ifdef _WIN32
        PIXEndEvent();
#endif

        g_Time += delta;
    }

    void OnResize(uint32_t width, uint32_t height) override
    {
        if (device)
        {
            if (width == 0 || height == 0)
                return;

            device->Resize(width, height);

            if (depthBuffer)
            {
                delete depthBuffer;
                depthBuffer = nullptr;
            }
            {
                AlcTextureDesc desc;
                desc.type = AlcTextureDesc::TextureType2D;
                desc.pixelFormat = AlcPixelFormat::D32_Float;
                desc.width = width;
                desc.height = height;
                desc.depth = 1;
                desc.arraySize = 1;
                desc.sampleCount = 1;
                desc.mipmapLevelCount = 1;
                desc.usage = AlcTextureUsage::DepthStencil;
                desc.access = Private;
                depthBuffer = device->CreateTexture(desc);
            }


            if (gBuffer_Albedo)
            {
                delete gBuffer_Albedo;
                gBuffer_Albedo = nullptr;
            }
            {
                AlcTextureDesc desc;
                desc.type = AlcTextureDesc::TextureType2D;
                desc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM;
                desc.width = width;
                desc.height = height;
                desc.depth = 1;
                desc.arraySize = 1;
                desc.sampleCount = 1;
                desc.mipmapLevelCount = 1;
                desc.usage = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
                desc.access = Private;
                gBuffer_Albedo = device->CreateTexture(desc);
            }
           

            if (gBuffer_Normal)
            {
                delete gBuffer_Normal;
                gBuffer_Normal = nullptr;
            }
            {
                AlcTextureDesc desc;
                desc.type = AlcTextureDesc::TextureType2D;
                desc.pixelFormat = AlcPixelFormat::R16G16B16A16_Float;
                desc.width = width;
                desc.height = height;
                desc.depth = 1;
                desc.arraySize = 1;
                desc.sampleCount = 1;
                desc.mipmapLevelCount = 1;
                desc.usage = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
                desc.access = Private;
                gBuffer_Normal = device->CreateTexture(desc);
            }

        }
    }

    void OnClosing() override
    {
        device->WaitIdle();
    }
};

int main(int argc, char** argv) 
{
    GameApp app;
    Application::Run(app);
    return 0;
}
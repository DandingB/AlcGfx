#include "application/Application.h"
#include "platform/Platform.h"
#include "graphics/GfxApiBase.h"
#include "graphics/Material.h"
#include "input/InputManager.h"
#include "math/math.h"
#include "system/FileSystem.h"

#define M_PI 3.14159f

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


Vertex2D quad[] = {

    {{-1.0, -3.0}, {0.0, 2.0}},
    {{-1.0, 1.0}, {0.0, 0.0}},
    {{3.0, 1.0}, {2.0, 0.0}},
};

class MeshComponent
{
public:
    AlcUUID m_MeshId;

    std::unordered_map<uint8_t, AlcUUID> m_MaterialInstances;

public:
    MeshComponent()
    {
    }
    MeshComponent(AlcUUID mesh)
    {
    }

    /* Gets the material instance reference if slot is available. Otherwise AlcUUID(0) */
    //AlcUUID GetMaterialReferenceFromSlot(uint8_t slot);
};

float g_Time = 0.f;
float g_TimeOfDay = 0.f;

class GameApp : public Application
{
    std::unique_ptr<AlcGraphicsDevice> device;

    std::unique_ptr<AlcTexture> depthBuffer;
    std::unique_ptr<AlcTexture> gBuffer_Albedo;
    std::unique_ptr<AlcTexture> gBuffer_Normal;
    std::unique_ptr<AlcTexture> gBuffer_WorldPos;

    std::unique_ptr<AlcPipelineState> pipelineState2D;
    std::unique_ptr<AlcBuffer> fullscreenQuad;



    std::unique_ptr<AlcPipelineState> computePipelineState;
    std::unique_ptr<AlcBuffer>  computeBuffer;
    std::unique_ptr<AlcTexture> texture2;

    AlcUUID material1Id;
    AlcUUID mi_MarsGround;

    AlcUUID mesh_Astronaut;
    AlcUUID mesh_MarsGround;

    AlcUUID tex_Astronaut;
    AlcUUID tex_MarsGround;

    AlcUUID anim_AstronautIdle;

    AlcSkeletonPose pose;

    MeshComponent meshComponent;


    CCamera camera;
    InputComponent inputComponent;

    float rot = 0.f;

public:
    GameApp()
    {
        
    }

    void Rotate(float value)
    {
        g_TimeOfDay += value;
        //rot += value;
    }

    void Initialize() override
    {
        device = std::unique_ptr<AlcGraphicsDevice>(MakeGraphicsDevice());

        device->Initialize(Platform::GetPlatformWindow());

        InputManager::Get().m_AxisMappings.AddAxisMapping("MoveForward");
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveForward", InputCode::W, 1.0);
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveForward", InputCode::S, -1.0);
        InputManager::Get().m_AxisMappings.AddAxisMapping("MoveLeftRight");
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveLeftRight", InputCode::D, 1.0);
        InputManager::Get().m_AxisMappings.AddAxisSource("MoveLeftRight", InputCode::A, -1.0);

        InputManager::Get().m_AxisMappings.AddAxisMapping("Rotate");
        InputManager::Get().m_AxisMappings.AddAxisSource("Rotate", InputCode::R, 0.3);
        InputManager::Get().m_AxisMappings.AddAxisSource("Rotate", InputCode::F, -0.3);

        InputManager::Get().m_AxisMappings.AddAxisMapping("LookX");
        InputManager::Get().m_AxisMappings.AddAxisMapping("LookY");
        InputManager::Get().m_AxisMappings.AddAxisSource("LookX", InputCode::MouseDeltaX, 0.2f);
        InputManager::Get().m_AxisMappings.AddAxisSource("LookY", InputCode::MouseDeltaY, 0.2f);

        InputManager::Get().RegisterInputComponent(&camera.inputComponent);
        InputManager::Get().RegisterInputComponent(&inputComponent);

        camera.SetupInput();

        inputComponent.BindAxis("Rotate", std::bind(&GameApp::Rotate, this, std::placeholders::_1));

        CreateRenderTargets(Platform::GetScreenWidth(), Platform::GetScreenHeight());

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
                { AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 0 },
                { AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 1 },
                { AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 2 },
                { AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Pixel, 0 },
            };
            pipelineDesc.renderTargets =
            {
                { AlcPixelFormat::R8G8B8A8_UNORM, false }
            };
            pipelineDesc.depthStencil = false;
            pipelineDesc.vertexShader = &vs1;
            pipelineDesc.pixelShader = &ps1;

            pipelineState2D = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
        }


        {
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Texture, AlcShaderAccess::ReadWrite, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Compute, 0 },
            };

            AlcShader cs1("_BUILD/shadercompute.shaderbin");
            computePipelineState = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
        }



        fullscreenQuad = std::unique_ptr<AlcBuffer>(device->CreateBuffer({ sizeof(quad), Shared }));
        memcpy(fullscreenQuad->Data(), quad, sizeof(quad));

        computeBuffer = std::unique_ptr<AlcBuffer>(device->CreateBuffer({sizeof(float)*1, Shared}));

        {
            AlcMeshSkinned* temp;
            LoadSkinnedMesh("./Game/assets/Astronaut.AlcAsset", &temp, &mesh_Astronaut, device.get());
            AlcResourceManager::AddResource(mesh_Astronaut, temp);
            pose.resize(temp->GetSkeleton().size());
        }
        {
            AlcMesh* temp;
            LoadMesh("./Game/assets/mars_ground.AlcAsset", &temp, &mesh_MarsGround, device.get());
            AlcResourceManager::AddResource(mesh_MarsGround, temp);
        }
        {
            AlcAnimation* temp;
            LoadAnimation("./Game/assets/Astronaut_AnimIdle.AlcAsset", &temp, &anim_AstronautIdle);
            AlcResourceManager::AddResource(anim_AstronautIdle, temp);
        }



        {
            AlcTexture* temp;
            LoadTexture("./Game/assets/mars_ground_diffuse.AlcAsset", &temp, &tex_MarsGround, device.get());
            AlcResourceManager::AddResource(tex_MarsGround, temp);
        }




        meshComponent.m_MeshId = mesh_Astronaut;


        //{
        //    AlcShader ps1("_BUILD/shaderPS.shaderbin");
        //    std::vector<AlcUUID> constantTextures;
        //    std::vector<ParamDesc> parameters = 
        //    {
        //        { "Tex_Albedo", ParamType::Texture }
        //    };
        //    AlcMaterial* material1 = new AlcMaterial(&ps1, constantTextures, parameters, device.get());
        //    material1Id = AlcUUID();
        //    AlcResourceManager::AddResource(material1Id, material1);
        //}

        {
            AlcMaterial* mat1;
            LoadMaterial("./Game/assets/M_Standard.AlcAsset", &mat1, &material1Id, device.get());
            AlcResourceManager::AddResource(material1Id, mat1);
        }
        {
            mi_MarsGround = AlcUUID();
            AlcMaterialInstance* materialInstance2 = new AlcMaterialInstance(material1Id);
            materialInstance2->AddTexture(tex_MarsGround);
            AlcResourceManager::AddResource(mi_MarsGround, materialInstance2);
        }



        AlcUUID miBaseColor1001 = AlcUUID();
        AlcUUID miBaseColor1002 = AlcUUID();
        AlcUUID miBaseColor1003 = AlcUUID();
        AlcUUID miBaseColor1004 = AlcUUID();
        AlcUUID miBaseColor1005 = AlcUUID();
        AlcUUID miBaseColor1006 = AlcUUID();
        AlcUUID miBaseColor1007 = AlcUUID();
        AlcUUID miBaseColor1008 = AlcUUID();

        {
            AlcUUID textureId;
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1001.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1001, materialInstance1);
        }

        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1002.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1002, materialInstance1);
        }
        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1003.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1003, materialInstance1);
        }

        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1004.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1004, materialInstance1);
        }

        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1005.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1005, materialInstance1);
        }

        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1006.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1006, materialInstance1);
        }

        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1007.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1007, materialInstance1);
        }

        {
            AlcUUID textureId = AlcUUID();
            AlcTexture* temp;
            LoadTexture("./Game/assets/BaseColor.1008.AlcAsset", &temp, &textureId, device.get());
            AlcResourceManager::AddResource(textureId, temp);

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(material1Id);
            materialInstance1->AddTexture(textureId);
            AlcResourceManager::AddResource(miBaseColor1008, materialInstance1);
        }
        meshComponent.m_MaterialInstances.insert({ 0, miBaseColor1001 });
        meshComponent.m_MaterialInstances.insert({ 1, miBaseColor1007 });
        meshComponent.m_MaterialInstances.insert({ 2, miBaseColor1006 });
        meshComponent.m_MaterialInstances.insert({ 3, mi_MarsGround });
        meshComponent.m_MaterialInstances.insert({ 4, mi_MarsGround });
        meshComponent.m_MaterialInstances.insert({ 5, miBaseColor1005 });
        meshComponent.m_MaterialInstances.insert({ 6, miBaseColor1005 });
        meshComponent.m_MaterialInstances.insert({ 7, miBaseColor1004 });
        meshComponent.m_MaterialInstances.insert({ 8, miBaseColor1008 });
        meshComponent.m_MaterialInstances.insert({ 9, miBaseColor1002 });
        meshComponent.m_MaterialInstances.insert({ 10, miBaseColor1003 });
        meshComponent.m_MaterialInstances.insert({ 11, mi_MarsGround });



        AlcUUID te;
        AlcMaterialInstance* mi;
        LoadMaterialInstance("./Game/assets/MI_BaseColor.1001.AlcAsset", &mi, &te);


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
            texture2 = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));
        }
    }

    void OnUpdate(float delta) override
    {   

        #ifdef _WIN32
        PIXBeginEvent(PIX_COLOR_DEFAULT, L"MainLoop");
        #endif

        InputManager::Get().Update(delta);

        //pose[15].m_Rotation = alc::quat::from_axis_angle(alc::vec3(0, 0, 1), rot);

        float aspectRatio = ((float)Platform::GetScreenWidth() / (float)Platform::GetScreenHeight());
        float fov = 90.f * (M_PI / 180.0f);
        float nearZ = 0.1f;
        float farZ = 100000.0f;

        alc::mat4 View = camera.GetViewMatrix();
        alc::mat4 Proj = alc::perspective(fov, aspectRatio, nearZ, farZ);


        int frame = device->BeginFrame();

        memcpy(computeBuffer->Data(), &g_Time, sizeof(float));

        AlcCommandBuffer* cmdBuffer1 = device->BeginCommandList();
        {
            cmdBuffer1->TransitionResource(texture2.get(), AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);

            cmdBuffer1->SetComputePipeline(computePipelineState.get());
            cmdBuffer1->BindTexture(0, texture2.get());
            cmdBuffer1->BindBuffer(1, computeBuffer.get());
            cmdBuffer1->Dispatch(32,32,1);

            cmdBuffer1->TransitionResource(texture2.get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
        }

        AlcCommandBuffer* cmdBuffer2 = device->BeginCommandList();
        {
            cmdBuffer2->TransitionResource(gBuffer_Albedo.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
            cmdBuffer2->TransitionResource(gBuffer_Normal.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
            cmdBuffer2->TransitionResource(gBuffer_WorldPos.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);

             AlcCommandBuffer::RenderPassOptions options = 
             {
                 { 
                     gBuffer_Albedo.get(),
                     gBuffer_Normal.get(),
                     gBuffer_WorldPos.get(),
                 },
                 depthBuffer.get(),
                 true
             };

            cmdBuffer2->BeginRenderPass(options);


            {
                alc::mat4 translationMatrix = alc::translate({ 0, 0, 0 });

                float angleInDegrees = g_Time / 2.f * 45.f;
                float angleInRadians = angleInDegrees * M_PI / 180.0f;
                alc::mat4 rotationMatrix = alc::rotateY(0);
                alc::mat4 scaleMatrix = alc::scale(alc::vec3(0.01, 0.01, 0.01));
                alc::mat4 modelMatrix = scaleMatrix * translationMatrix * rotationMatrix;


                struct TransformationData {
                    alc::mat4 modelMatrix;
                    alc::mat4 viewMatrix;
                    alc::mat4 perspectiveMatrix;

                    alc::mat4 bones[128];
                } transformationData = { modelMatrix, View, Proj };

                AlcMeshSkinned* mesh = (AlcMeshSkinned*)AlcResourceManager::GetResource(mesh_Astronaut);
                AlcAnimation* anim = (AlcAnimation*)AlcResourceManager::GetResource(anim_AstronautIdle);
                SetAnimation(g_Time, anim, pose);

                if (g_Time > anim->DurationInSeconds())
                    g_Time = 0;

                CalculateGlobalBoneTransforms(mesh->GetSkeleton(), pose, transformationData.bones);

                AlcMaterial* material = (AlcMaterial*)AlcResourceManager::GetResource(material1Id);

                material->BindMaterial(cmdBuffer2, mesh->GetVertexType());

                cmdBuffer2->BindDynamicBuffer(0, sizeof(alc::mat4) * (3 + mesh->GetSkeleton().size()), &transformationData);
                
                int i = 0;
                for (AlcMeshSubset& subset : mesh->GetSubsets())
                {
                    AlcMaterialInstance* materialInstance = (AlcMaterialInstance*)AlcResourceManager::GetResource(meshComponent.m_MaterialInstances.at(i));
                    materialInstance->BindResources(cmdBuffer2);

                    cmdBuffer2->BindVertexBuffer(subset.GetVertexBuffer());
                    cmdBuffer2->BindIndexBuffer(subset.GetIndexBuffer());
                    cmdBuffer2->DrawIndexed(subset.GetNumIndicies());
                    i++;
                }
            }

            {
                alc::mat4 translationMatrix = alc::translate({ 0, -1.0,-5.0 });

                float angleInDegrees = g_Time / 2.f * 45.f;
                float angleInRadians = angleInDegrees * M_PI / 180.0f;
                alc::mat4 rotationMatrix = alc::rotateY(0);
                alc::mat4 scaleMatrix = alc::scale(alc::vec3(1, 1, 1));
                alc::mat4 modelMatrix = scaleMatrix * translationMatrix * rotationMatrix;

                struct TransformationData {
                    alc::mat4 modelMatrix;
                    alc::mat4 viewMatrix;
                    alc::mat4 perspectiveMatrix;
                } transformationData = { modelMatrix, View, Proj };

                AlcMesh* mesh = (AlcMesh*)AlcResourceManager::GetResource(mesh_MarsGround);
                AlcMaterial* material = (AlcMaterial*)AlcResourceManager::GetResource(material1Id);
                AlcMaterialInstance* materialInstance = (AlcMaterialInstance*)AlcResourceManager::GetResource(mi_MarsGround);

                material->BindMaterial(cmdBuffer2, mesh->GetVertexType());
                materialInstance->BindResources(cmdBuffer2);

                cmdBuffer2->BindDynamicBuffer(0, sizeof(TransformationData), &transformationData);

                mesh->DrawMesh(cmdBuffer2);
            }

            cmdBuffer2->TransitionResource(gBuffer_Albedo.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
            cmdBuffer2->TransitionResource(gBuffer_Normal.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
            cmdBuffer2->TransitionResource(gBuffer_WorldPos.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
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
             cmdBuffer3->SetGraphicsPipeline(pipelineState2D.get());

             cmdBuffer3->BindTexture(0, gBuffer_Albedo.get());
             cmdBuffer3->BindTexture(1, gBuffer_Normal.get());
             cmdBuffer3->BindTexture(2, gBuffer_WorldPos.get());

             float fov2 = 90.f;

             struct Data {
                 alc::vec3 cameraPos;
                 float _pad;
                 alc::mat4 invView;
                 alc::mat4 invProj;
             //} data = { camera.GetPosition(), 0.f, View, fov2};
             } data = { camera.GetPosition(), g_TimeOfDay, alc::transpose(alc::inverse(View)),alc::transpose(alc::inverse(Proj))};

             cmdBuffer3->BindDynamicBuffer(3, sizeof(Data), &data);

             cmdBuffer3->BindVertexBuffer(fullscreenQuad.get());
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

            depthBuffer.reset();
            gBuffer_Albedo.reset();
            gBuffer_Normal.reset();
            gBuffer_WorldPos.reset();
     
            CreateRenderTargets(width, height);
        }
    }

    void OnClosing() override
    {
        device->WaitIdle();

        AlcResourceManager::Clean();
    }

    void CreateRenderTargets(uint32_t width, uint32_t height)
    {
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
            depthBuffer = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));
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
            gBuffer_Albedo = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));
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
            gBuffer_Normal = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            desc.width = width;
            desc.height = height;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
            desc.access = Private;
            gBuffer_WorldPos = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));
        }
    }

    void LoadAllAssets()
    {
        
    }
};

int main(int argc, char** argv) 
{
    GameApp app;
    Application::Run(app);
    return 0;
}
#include "application/Application.h"
#include "platform/Platform.h"
#include "graphics/GfxApiBase.h"
#include "graphics/Material.h"
#include "input/InputManager.h"
#include "math/math.h"
#include "system/FileSystem.h"
#include "world/Scene.h"

#define IMGUI_IMPL
#include "imgui/imgui.h"

#define M_PI 3.14159f

#include "Camera.h"

#ifdef _WIN32
#include <Windows.h>
#include <pix3.h>
#endif

#include <sstream>
#include <cmath>
#include <random>

static int prefilterSampleCount = 1024;
static int atmosphereStepCount = 16;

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

    {{-1.0, 1.0}, {0.0, 0.0}},
    {{-1.0, -3.0}, {0.0, 2.0}},
    {{3.0, 1.0}, {2.0, 0.0}},
};

static float specular = 0.05f;


struct FrameResources
{
    // Textures
    std::unique_ptr<AlcTexture> depthBuffer;
    std::unique_ptr<AlcTexture> gBuffer_Albedo;
    std::unique_ptr<AlcTexture> gBuffer_Normal;
    std::unique_ptr<AlcTexture> gBuffer_WorldPos;
    std::unique_ptr<AlcTexture> shadowMap;
    std::unique_ptr<AlcTexture> cubeMap;
    std::unique_ptr<AlcTexture> cubeMapIrradiance;
    std::unique_ptr<AlcTexture> final;

	//Texture Views
    std::unique_ptr<AlcTextureView> depthBufferView;
    std::unique_ptr<AlcTextureView> gBuffer_AlbedoView;
    std::unique_ptr<AlcTextureView> gBuffer_NormalView;
    std::unique_ptr<AlcTextureView> gBuffer_WorldPosView;
    std::unique_ptr<AlcTextureView> shadowMapView;
    std::unique_ptr<AlcTextureView> cubeMapView;
    std::unique_ptr<AlcTextureView> cubeMapViewMip[10];
    std::unique_ptr<AlcTextureView> cubeMapViewRT[6];
    std::unique_ptr<AlcTextureView> cubeMapIrradianceView;
    std::unique_ptr<AlcTextureView> cubeMapIrradianceView2;
    std::unique_ptr<AlcTextureView> finalView;

	AlcTextureView* gBufferViews[4];
};


class GameApp : public Application
{
    std::unique_ptr<AlcGraphicsDevice> device;

	FrameResources frameResources;

    std::unique_ptr<AlcPipelineState> pi_PBR;
    std::unique_ptr<AlcPipelineState> pi_CubeMap;
    std::unique_ptr<AlcPipelineState> pi_IrradanceConv;
    std::unique_ptr<AlcPipelineState> pi_PrefilterRoughness;
    std::unique_ptr<AlcPipelineState> pi_Final;
    std::unique_ptr<AlcBuffer> fullscreenQuad;

    std::unique_ptr<AlcPipelineState> computePipelineState;
    std::unique_ptr<AlcBuffer>  computeBuffer;
    std::unique_ptr<AlcBuffer>  computeWriteBuffer;
    std::unique_ptr<AlcTexture> texture2;
    std::unique_ptr<AlcTextureView> texture2View;

    AlcUUID m_Standard = AlcUUID(0xe9cb6251f0ab897d);
    AlcUUID m_Color = AlcUUID(0);
    AlcUUID m_Parallax = AlcUUID(0);
    AlcUUID m_Foliage = AlcUUID(0);

    AlcUUID mi_MarsGround = AlcUUID(0);
    AlcUUID mi_Color = AlcUUID(0);

    AlcUUID mesh_Astronaut = AlcUUID(0x8bb6c337f46e2044);
    AlcUUID mesh_MarsGround = AlcUUID(0xfe5d5d9279e465f);
    AlcUUID mesh_Sphere = AlcUUID(0x575712c8cef53769);
    AlcUUID anim_AstronautIdle = AlcUUID(0x819ed2d98ee1e3ac);

    World m_GameWorld;

    SkinnedMeshEntity* astronaut1;

    alc::mat4 cubemapViewMatrices[6];

    CCamera camera;
    InputComponent inputComponent;

    struct
    {
        alc::vec4 color;
		alc::vec4 params; // x: roughness, y: metallic, z: unused, w: unused
	} colorParams;


    float       m_Time = 0.f;
    alc::vec3   m_LightDirection = alc::normalize(alc::vec3(1.f, 0.f, 0.f));
    unsigned int m_BufferSelection = 0;

    bool m_EnableSSR = false;
    bool m_LivePrefiltering = false;
    bool m_ShowImGui = true;


public:
    GameApp()
    {
        
    }

    void BufferCycle()
    {
        
	}

    void Initialize() override
    {
#ifdef IMGUI_IMPL
        IMGUI_CHECKVERSION();

        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        //io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif

        device = std::unique_ptr<AlcGraphicsDevice>(MakeGraphicsDevice());

        device->Initialize(Platform::GetPlatformWindow());

        InputManager::Get().m_ActionMappings.AddMapping("Jump", InputCode::Space);
        InputManager::Get().m_ActionMappings.AddMapping("GrabCamera", InputCode::MouseButtonRight);
        InputManager::Get().m_ActionMappings.AddMapping("BufferCycle", InputCode::E);
        InputManager::Get().m_ActionMappings.AddMapping("ImGuiToggle", InputCode::Tab);
        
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

        inputComponent.BindAction("BufferCycle", KeyState::KEY_PRESSED, [this]() {
            m_BufferSelection = ++m_BufferSelection % 4;
        });

        inputComponent.BindAction("ImGuiToggle", KeyState::KEY_PRESSED, [this]() {
            m_ShowImGui = !m_ShowImGui;
        });

        CreateRenderTargets(Platform::GetScreenWidth(), Platform::GetScreenHeight());
		InitPipelineStates();
        LoadAllAssets(device.get());

        fullscreenQuad = std::unique_ptr<AlcBuffer>(device->CreateBuffer({ sizeof(quad), AlcBufferUsage::ShaderRead, AlcCpuAccess::Shared }));
        memcpy(fullscreenQuad->Data(), quad, sizeof(quad));

        computeBuffer = std::unique_ptr<AlcBuffer>(device->CreateBuffer({sizeof(float)*1, AlcBufferUsage::ShaderRead, AlcCpuAccess::Shared }));
        computeWriteBuffer = std::unique_ptr<AlcBuffer>(device->CreateBuffer({sizeof(float)* 36, AlcBufferUsage::ShaderWrite, AlcCpuAccess::Private }));


        
        astronaut1 = m_GameWorld.CreateEntity<SkinnedMeshEntity>(mesh_Astronaut);
        alc::vec3& scale = astronaut1->GetTransform().GetScale();
        scale *= 0.01;



        {
            AlcShader ps("_BUILD/shaders/ColorPS.shaderbin");

            AlcMaterialDesc matDesc = {};
            matDesc.pixelShader = &ps;
            matDesc.parameters =
            {
                { "PBR_params", ParamType::Buffer }
            };
            matDesc.twoSided = false;
            AlcMaterial* material1 = new AlcMaterial(matDesc, device.get());
            m_Color = AlcUUID();
            AlcResourceManager::AddResource(m_Color, material1);
        }

        {
            AlcShader ps("_BUILD/shaders/ParallaxPS.shaderbin");

            AlcMaterialDesc matDesc = {};
            matDesc.pixelShader = &ps;
            matDesc.parameters =
            {
                { "diffuse", ParamType::Texture },
                { "normal", ParamType::Texture },
                { "maps", ParamType::Texture },
                { "viewPos", ParamType::Buffer },
            };
            matDesc.twoSided = true;
            AlcMaterial* material1 = new AlcMaterial(matDesc, device.get());
            m_Parallax = AlcUUID();
            AlcResourceManager::AddResource(m_Parallax, material1);
        }

        {
            AlcShader ps("_BUILD/shaders/M_Foliage_PS.shaderbin");

            AlcMaterialDesc matDesc = {};
            matDesc.pixelShader = &ps;
            matDesc.parameters =
            {
                { "diffuse", ParamType::Texture },
                { "normal", ParamType::Texture },
            };
            matDesc.twoSided = true;
            AlcMaterial* material1 = new AlcMaterial(matDesc, device.get());
            m_Foliage = AlcUUID();
            AlcResourceManager::AddResource(m_Foliage, material1);
        }

        
        mi_Color = AlcUUID();
        AlcMaterialInstance* materialInstance2 = new AlcMaterialInstance(m_Color);
        materialInstance2->AddData(&colorParams, sizeof(colorParams));
        AlcResourceManager::AddResource(mi_Color, materialInstance2);
        
        

        for (int x = -10; x < 10; x++)
        {
            for (int z = -10; z < 10; z++)
            {
                MeshEntity* sphere1 = m_GameWorld.CreateEntity<MeshEntity>(mesh_Sphere);
                alc::vec3& pos = sphere1->GetTransform().GetPosition();
                alc::vec3& scale1 = sphere1->GetTransform().GetScale();
                pos += alc::vec3(x, 1, z);
                scale1 *= 0.1;
                sphere1->SetMaterialInstance(0, mi_Color);
            }
        }


        {
            AlcUUID mi_Fern = AlcUUID();
            AlcMaterialInstance* materialInstanceFern = new AlcMaterialInstance(m_Foliage);
            materialInstanceFern->AddTexture(AlcUUID(0xe76b6fad6720f67));
            materialInstanceFern->AddTexture(AlcUUID(0x480782a166663a3));
            AlcResourceManager::AddResource(mi_Fern, materialInstanceFern);

            std::random_device dev;
            std::mt19937 rng(dev());
            std::uniform_int_distribution<std::mt19937::result_type> dist20(1, 40);
            std::uniform_int_distribution<std::mt19937::result_type> dist10(1, 10);


            for (int i = 0; i < 500; i++)
            {
                int ran1 = dist20(rng);
                int ran2 = dist20(rng);
                float ran3 = (float)dist10(rng);

                MeshEntity* fern1 = m_GameWorld.CreateEntity<MeshEntity>(AlcUUID(0xa3b19c8660e4aba4));
                alc::vec3& pos1 = fern1->GetTransform().GetPosition();
                alc::vec3& scale1 = fern1->GetTransform().GetScale();
                alc::quat& roation = fern1->GetTransform().GetRotation();
                pos1 += alc::vec3((float)ran1 - 20, 0, (float)ran2 - 20);
                scale1 *= (ran3 / 500) + 0.1;
                roation = alc::quat::from_axis_angle(alc::vec3(0, 1, 0), ran3);
                fern1->SetMaterialInstance(0, mi_Fern);
            }

           
           
        }

        MeshEntity* ground1 = m_GameWorld.CreateEntity<MeshEntity>(mesh_MarsGround);



        {
            mi_MarsGround = AlcUUID();
            AlcMaterialInstance* materialInstance2 = new AlcMaterialInstance(m_Parallax);
            materialInstance2->AddTexture(AlcUUID(0x99cd942140278dec));
            materialInstance2->AddTexture(AlcUUID(0x2fba5d9579d2f3e6));
            materialInstance2->AddTexture(AlcUUID(0x60a945e565b3f82d));
            materialInstance2->AddData(&camera.GetPosition(), sizeof(alc::vec3));
            AlcResourceManager::AddResource(mi_MarsGround, materialInstance2);
            ground1->SetMaterialInstance(0, mi_MarsGround);


        }

        InitMeshComponent(astronaut1);
        CreateTextures();
        CreateCubemaps();
    }

    void OnUpdate(float delta) override
    {   

        #ifdef _WIN32
        PIXBeginEvent(PIX_COLOR_DEFAULT, L"MainLoop");
        #endif

        InputManager::Get().Update(delta);



        AlcMeshSkinned* mesh = (AlcMeshSkinned*)AlcResourceManager::GetResource(mesh_Astronaut);
        AlcAnimation* anim = (AlcAnimation*)AlcResourceManager::GetResource(anim_AstronautIdle);
        astronaut1->GetPose().resize(mesh->GetSkeleton().size());
        astronaut1->GetGlobalBoneTransforms().resize(mesh->GetSkeleton().size());
        SetAnimation(m_Time, anim, astronaut1->GetPose());

        CalculateGlobalBoneTransforms(mesh->GetSkeleton(), astronaut1->GetPose(), astronaut1->GetGlobalBoneTransforms().data());

        if (m_Time > anim->DurationInSeconds())
            m_Time = 0;


        //pose[15].m_Rotation = alc::quat::from_axis_angle(alc::vec3(0, 0, 1), rot);

        float aspectRatio = ((float)Platform::GetScreenWidth() / (float)Platform::GetScreenHeight());
        float fov = camera.GetFov() * (M_PI / 180.0f);
        float nearZ = 0.1f;
        float farZ = 100000.0f;

        alc::mat4 View = camera.GetViewMatrix();
        alc::mat4 Proj = alc::perspective(fov, aspectRatio, nearZ, farZ);

        alc::mat4 lightView = alc::lookAt(camera.GetPosition() + -m_LightDirection * 500.f, camera.GetPosition(), alc::vec3(0, 1, 0));
        alc::mat4 lightProj = alc::orthographic(10.f, 10.f, 0.1f, 1000.0f);

        m_GameWorld.ClearAndSort();

#ifdef _WIN32
        PIXBeginEvent(PIX_COLOR_DEFAULT, L"Wait");
#endif
        int frame = device->BeginFrame();
#ifdef _WIN32
        PIXEndEvent();
#endif
        RenderImGui();

        memcpy(computeBuffer->Data(), &m_Time, sizeof(float));

        AlcCommandBuffer* cmdBuffer1 = device->BeginCommandList();
		RenderPass_Compute(cmdBuffer1);

        AlcCommandBuffer* cmdBuffer12 = device->BeginCommandList();
		RenderPass_Cubemap(cmdBuffer12, View, Proj);

        AlcCommandBuffer* cmdBuffer2 = device->BeginCommandList();
        RenderPass_ShadowMap(cmdBuffer2, lightView, lightProj);

        AlcCommandBuffer* cmdBuffer3 = device->BeginCommandList();
		RenderPass_GBuffer(cmdBuffer3, View, Proj);

        AlcCommandBuffer* cmdBuffer4 = device->BeginCommandList();
		RenderPass_PBR(cmdBuffer4, View, Proj, lightView, lightProj);

        AlcCommandBuffer* cmdToSubmit[] = {cmdBuffer1, cmdBuffer12, cmdBuffer2,cmdBuffer3,cmdBuffer4};
        device->SubmitFrame(cmdToSubmit, 5);

#ifdef _WIN32
        PIXEndEvent();
#endif

        m_Time += delta;

    }

    void OnResize(uint32_t width, uint32_t height) override
    {
        if (device)
        {
            if (width == 0 || height == 0)
                return;

            device->WaitIdle();

            device->Resize(width, height);

            frameResources.depthBuffer.reset();
            frameResources.gBuffer_Albedo.reset();
            frameResources.gBuffer_Normal.reset();
            frameResources.gBuffer_WorldPos.reset();
     
            CreateRenderTargets(width, height);
        }
    }

    void OnClosing() override
    {
        device->WaitIdle();

        AlcResourceManager::Clean();
    }

    void RenderPass_Compute(AlcCommandBuffer* cmdBuffer)
    {
        cmdBuffer->TransitionResource(texture2.get(), AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);
        cmdBuffer->SetComputePipeline(computePipelineState.get());
        cmdBuffer->BindTexture(0, texture2View.get());
        cmdBuffer->BindBuffer(1, computeBuffer.get());
        cmdBuffer->BindBuffer(2, computeWriteBuffer.get());
        cmdBuffer->Dispatch(4, 4, 1);
        cmdBuffer->TransitionResource(texture2.get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
	}

    void RenderPass_Cubemap(AlcCommandBuffer* cmdBuffer, alc::mat4& view, alc::mat4& proj)
    {
        cmdBuffer->TransitionResource(frameResources.cubeMap.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.cubeMapIrradiance.get(), AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);

		alc::mat4 projMatrix = alc::perspective(90.f * (M_PI / 180.0f), 1.f, 0.1f, 100000.0f);

        for (int i = 0; i < 6; i++)
        {
            AlcCommandBuffer::RenderPassOptions options =
            {
                {
                    frameResources.cubeMapViewRT[i].get(),
                },
                nullptr,
                true
            };
            cmdBuffer->BeginRenderPass(options);

            struct TransformationData {
                alc::vec3 cameraPosition;
                float _padding;
                alc::vec3 lightDirection;
                float _padding2;
                alc::mat4 invView;
                alc::mat4 invProj;
            } transformationData = {
                alc::vec3({ 0, 0, 0 }),
                0,
                m_LightDirection,
                0,
                alc::inverse(cubemapViewMatrices[i]),
                alc::inverse(projMatrix),
            };

            cmdBuffer->SetGraphicsPipeline(pi_CubeMap.get());
            cmdBuffer->BindDynamicBuffer(0, sizeof(transformationData), &transformationData);
            cmdBuffer->Draw(3);
		}


        {
            AlcTextureDesc& cubeMapDesc = frameResources.cubeMapIrradiance->GetDesc();

            cmdBuffer->SetComputePipeline(pi_IrradanceConv.get());
            cmdBuffer->BindTexture(0, frameResources.cubeMapView.get());
            cmdBuffer->BindTexture(1, frameResources.cubeMapIrradianceView2.get());
            cmdBuffer->Dispatch(cubeMapDesc.width / 8, cubeMapDesc.height / 8, 6);
        }

        {
            AlcTextureDesc& cubeMapDesc = frameResources.cubeMap->GetDesc();

            for (uint32_t mipLevel = 1; mipLevel < cubeMapDesc.mipmapLevelCount; mipLevel++)
            {

                uint32_t mipSize = (uint32_t)(cubeMapDesc.width / std::pow(2, mipLevel));

                struct
                {
                    uint32_t mipSize;
                    uint32_t mipLevel;
                    uint32_t numSamples;
                    float    roughness;
                } params = {
                    mipSize,
                    mipLevel,
                    (uint32_t)prefilterSampleCount,
                    (float)mipLevel / (cubeMapDesc.mipmapLevelCount - 1)
                };

                cmdBuffer->SetComputePipeline(pi_PrefilterRoughness.get());
                cmdBuffer->BindTexture(0, frameResources.cubeMapView.get());
                cmdBuffer->BindTexture(1, frameResources.cubeMapViewMip[mipLevel].get());
                cmdBuffer->BindDynamicBuffer(2, sizeof(params), &params);
                cmdBuffer->Dispatch(mipSize/8, mipSize/8, 6);
            }
        }


		cmdBuffer->TransitionResource(frameResources.cubeMap.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
		cmdBuffer->TransitionResource(frameResources.cubeMapIrradiance.get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
	}

    void RenderPass_ShadowMap(AlcCommandBuffer* cmdBuffer, alc::mat4& lightView, alc::mat4& lightProj)
    {

        AlcCommandBuffer::RenderPassOptions options =
        {
            {
            },
            frameResources.shadowMapView.get(),
            true
        };

        cmdBuffer->BeginRenderPass(options);


        m_GameWorld.Render(lightView, lightProj, cmdBuffer);

    }

    void RenderPass_GBuffer(AlcCommandBuffer* cmdBuffer, alc::mat4& view, alc::mat4& proj)
    {
        cmdBuffer->TransitionResource(frameResources.gBuffer_Albedo.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.gBuffer_Normal.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.gBuffer_WorldPos.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);

        AlcCommandBuffer::RenderPassOptions options =
        {
            {
                frameResources.gBuffer_AlbedoView.get(),
                frameResources.gBuffer_NormalView.get(),
                frameResources.gBuffer_WorldPosView.get(),
            },
            frameResources.depthBufferView.get(),
            true
        };

        cmdBuffer->BeginRenderPass(options);

        m_GameWorld.Render(view, proj, cmdBuffer);

        cmdBuffer->TransitionResource(frameResources.gBuffer_Albedo.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(frameResources.gBuffer_Normal.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(frameResources.gBuffer_WorldPos.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
    }

    

    void RenderPass_PBR(AlcCommandBuffer* cmdBuffer, alc::mat4& view, alc::mat4& proj, alc::mat4& lightView, alc::mat4& lightProj)
    {
        cmdBuffer->TransitionResource(frameResources.final.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);

        AlcCommandBuffer::RenderPassOptions options = 
        {
            { frameResources.finalView.get()},
            nullptr,
            true
        };
        cmdBuffer->BeginRenderPass(options);
        cmdBuffer->SetGraphicsPipeline(pi_PBR.get());

        cmdBuffer->BindTexture(0, frameResources.gBuffer_AlbedoView.get());
        cmdBuffer->BindTexture(1, frameResources.gBuffer_NormalView.get());
        cmdBuffer->BindTexture(2, frameResources.gBuffer_WorldPosView.get());
        cmdBuffer->BindTexture(3, frameResources.shadowMapView.get());
        cmdBuffer->BindTexture(4, frameResources.cubeMapView.get());
        cmdBuffer->BindTexture(5, frameResources.cubeMapIrradianceView.get());
        cmdBuffer->BindTexture(6, frameResources.depthBufferView.get());

		AlcTexture2D* bdrfLUT = (AlcTexture2D*)AlcResourceManager::GetResource(AlcUUID(0xe26a9df8bc079665));
        cmdBuffer->BindTexture(7, bdrfLUT->GetTextureView());

        float fov2 = 90.f;

        struct {
            alc::vec3 cameraPos;
            float _padding;
            alc::vec3 lightDirection;
            float _padding2;
            alc::mat4 view;
            alc::mat4 proj;
            alc::mat4 invView;
            alc::mat4 invProj;
            alc::mat4 lightView;
            alc::mat4 lightProj;
            alc::vec4 exposure;
        } data = { 
            camera.GetPosition(),
            0,
            m_LightDirection,
            0,
            view,
            proj,
            alc::inverse(view),
            alc::inverse(proj),
            lightView,
            lightProj,
			alc::vec4(camera.GetExposure(),specular,0,0),
        };

        cmdBuffer->BindDynamicBuffer(8, sizeof(data), &data);
        cmdBuffer->BindBuffer(9, computeWriteBuffer.get());

        //cmdBuffer->BindVertexBuffer(fullscreenQuad.get());
        cmdBuffer->Draw(3);


        cmdBuffer->TransitionResource(frameResources.final.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(device->GetCurrentBackbuffer(), AlcResourceState::Present, AlcResourceState::RenderTarget);

        AlcCommandBuffer::RenderPassOptions options2 =
        {
            { device->GetCurrentBackbufferView() },
            nullptr,
            true
        };
        cmdBuffer->BeginRenderPass(options2);
        cmdBuffer->SetGraphicsPipeline(pi_Final.get());
        cmdBuffer->BindTexture(0, frameResources.gBufferViews[m_BufferSelection]);
		cmdBuffer->Draw(3);

        cmdBuffer->TransitionResource(device->GetCurrentBackbuffer(), AlcResourceState::RenderTarget, AlcResourceState::Present);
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
            desc.usage = AlcTextureUsage::DepthStencil | AlcTextureUsage::ShaderRead;
            desc.access = AlcCpuAccess::Private;
            frameResources.depthBuffer = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

			AlcTextureViewDesc viewDesc;
			viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
			viewDesc.pixelFormat = AlcPixelFormat::D32_Float;
            viewDesc.baseMipLevel = 0;
			viewDesc.mipCount = 1;
			viewDesc.baseArrayLayer = 0;
			viewDesc.arraySize = 1;
            frameResources.depthBufferView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.depthBuffer.get()));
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
            desc.access = AlcCpuAccess::Private;
            frameResources.gBuffer_Albedo = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            frameResources.gBuffer_AlbedoView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.gBuffer_Albedo.get()));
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
            desc.access = AlcCpuAccess::Private;
            frameResources.gBuffer_Normal = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            frameResources.gBuffer_NormalView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.gBuffer_Normal.get()));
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
            desc.access = AlcCpuAccess::Private;
            frameResources.gBuffer_WorldPos = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            frameResources.gBuffer_WorldPosView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.gBuffer_WorldPos.get()));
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
            desc.access = AlcCpuAccess::Private;
            frameResources.final = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            frameResources.finalView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.final.get()));
        }

        frameResources.gBufferViews[0] = frameResources.finalView.get();
		frameResources.gBufferViews[1] = frameResources.gBuffer_AlbedoView.get();
		frameResources.gBufferViews[2] = frameResources.gBuffer_NormalView.get();
		frameResources.gBufferViews[3] = frameResources.gBuffer_WorldPosView.get();
    }

    void InitPipelineStates()
    {
        // PBR pipeline state
        {
            AlcShader vs1("_BUILD/shaders/FullscreenVS.shaderbin");
            AlcShader ps1("_BUILD/shaders/DeferredPS.shaderbin");

            AlcGraphicsPipelineDesc pipelineDesc = {};
            pipelineDesc.inputLayout =
            {
                /*              { "POSITION", Float2 },
                              { "TEXCOORD", Float2 },*/
            };
            pipelineDesc.bindingLayout =
            {
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 0 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 1 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 2 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 3 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 4 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 5 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 6 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 7 },
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Pixel, 0 },
                { AlcBindingType::Buffer, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 8 },
            };
            pipelineDesc.renderTargets =
            {
                { AlcPixelFormat::R32G32B32A32_Float, false }
            };
            pipelineDesc.windingOrder = AlcFrontFace::CounterClockwise;
            pipelineDesc.cullMode = AlcCullMode::Back;
            pipelineDesc.depthStencil = false;
            pipelineDesc.vertexShader = &vs1;
            pipelineDesc.pixelShader = &ps1;

            AlcSampler sampler1;
            sampler1.stages = AlcShaderStage::Pixel;
            sampler1.addressModeU = AlcSampler::Clamp;
            sampler1.addressModeV = AlcSampler::Clamp;

            AlcSampler sampler2;
            sampler2.compareFunction = AlcSampler::LessEqual;
            sampler2.stages = AlcShaderStage::Pixel;

            pipelineDesc.staticSamplers = {
                sampler1, sampler2
            };

            pi_PBR = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
        }

        // Cube map pipeline state
        {
            AlcShader vs1("_BUILD/shaders/CubeVS.shaderbin");
            AlcShader ps1("_BUILD/shaders/CubePS.shaderbin");

            AlcGraphicsPipelineDesc pipelineDesc = {};
            pipelineDesc.inputLayout =
            {
                /*              { "POSITION", Float2 },
                              { "TEXCOORD", Float2 },*/
            };
            pipelineDesc.bindingLayout =
            {
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Pixel, 0 },
            };
            pipelineDesc.renderTargets =
            {
                { AlcPixelFormat::R32G32B32A32_Float, false }
            };
            pipelineDesc.windingOrder = AlcFrontFace::CounterClockwise;
            pipelineDesc.cullMode = AlcCullMode::Back;
            pipelineDesc.depthStencil = false;
            pipelineDesc.vertexShader = &vs1;
            pipelineDesc.pixelShader = &ps1;

            pi_CubeMap = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
        }

        // Irradiance convolution pipeline state
        {
            AlcShader cs1("_BUILD/shaders/IrradianceConvolutionCS.shaderbin");
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 1 },
            };
            
            pi_IrradanceConv = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
        }

		// Prefiltered environment map pipeline state
        {
            AlcShader cs1("_BUILD/shaders/PrefilterRoughnessCS.shaderbin");
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 1 },
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Compute, 0 },
            };
 
            pi_PrefilterRoughness = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
        }

		// Final composition pipeline state
        {
            AlcShader vs1("_BUILD/shaders/FullscreenVS.shaderbin");
            AlcShader ps1("_BUILD/shaders/CompositePS.shaderbin");

            AlcGraphicsPipelineDesc pipelineDesc = {};
            pipelineDesc.inputLayout = {};
            pipelineDesc.bindingLayout =
            {
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 0 },
            };
            pipelineDesc.renderTargets =
            {
                { AlcPixelFormat::R8G8B8A8_UNORM, false }
            };
            pipelineDesc.windingOrder = AlcFrontFace::CounterClockwise;
            pipelineDesc.cullMode = AlcCullMode::Back;
            pipelineDesc.depthStencil = false;
            pipelineDesc.vertexShader = &vs1;
            pipelineDesc.pixelShader = &ps1;
            pipelineDesc.staticSamplers = {
                AlcSampler()
            };

            pi_Final = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
        }



        {
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Buffer, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 1 },
            };

            AlcShader cs1("_BUILD/shaders/shadercompute.shaderbin");
            computePipelineState = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
        }
    }

    void InitMeshComponent(SkinnedMeshEntity* entity)
    {
        AlcUUID miBaseColor1001 = AlcUUID();
        AlcUUID miBaseColor1002 = AlcUUID();
        AlcUUID miBaseColor1003 = AlcUUID();
        AlcUUID miBaseColor1004 = AlcUUID();
        AlcUUID miBaseColor1005 = AlcUUID();
        AlcUUID miBaseColor1006 = AlcUUID();
        AlcUUID miBaseColor1007 = AlcUUID();
        AlcUUID miBaseColor1008 = AlcUUID();

        {

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0xfcb6956ff4cd1e52));
            materialInstance1->AddTexture(AlcUUID(0xab21d9afee1640c4));
            materialInstance1->AddTexture(AlcUUID(0xc02a322b752a1abe));
            AlcResourceManager::AddResource(miBaseColor1001, materialInstance1);
        }

        {
            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0x931855135ff8067f));
            materialInstance1->AddTexture(AlcUUID(0xe1c0584f7ce900b7));
            materialInstance1->AddTexture(AlcUUID(0xaf656cf6c87f5f11));
            AlcResourceManager::AddResource(miBaseColor1002, materialInstance1);
        }
        {

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0x484886d8c4db6a4d));
            materialInstance1->AddTexture(AlcUUID(0xc373414bd13a199a));
            materialInstance1->AddTexture(AlcUUID(0x3f3adbff1b9ac362));
            AlcResourceManager::AddResource(miBaseColor1003, materialInstance1);
        }

        {
            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0xe2d6aa646ca7e68));
            materialInstance1->AddTexture(AlcUUID(0x8392f97d051a7489));
            materialInstance1->AddTexture(AlcUUID(0x501da8dfe87f6f97));
            AlcResourceManager::AddResource(miBaseColor1004, materialInstance1);
        }

        {
            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0x7904a74887e15d));
            materialInstance1->AddTexture(AlcUUID(0xbb079abee7ccbea4));
            materialInstance1->AddTexture(AlcUUID(0x98804729a45508c9));
            AlcResourceManager::AddResource(miBaseColor1005, materialInstance1);
        }

        {
            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0x64cc3f977b51cd01));
            materialInstance1->AddTexture(AlcUUID(0xd7a292c4d039dd70));
            materialInstance1->AddTexture(AlcUUID(0xce866b5836714358));
            AlcResourceManager::AddResource(miBaseColor1006, materialInstance1);
        }

        {

            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0x72cbf0a5cc0123d9));
            materialInstance1->AddTexture(AlcUUID(0x1e347da6f5c347bd));
            materialInstance1->AddTexture(AlcUUID(0x9bfa5fe5aed105ce));
            AlcResourceManager::AddResource(miBaseColor1007, materialInstance1);
        }

        {
            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0xc9c6c8ab0ae3c37));
            materialInstance1->AddTexture(AlcUUID(0x1d2620ed8c6ef817));
            materialInstance1->AddTexture(AlcUUID(0xbd2306a2fdddfb47));
            AlcResourceManager::AddResource(miBaseColor1008, materialInstance1);
        }
        entity->SetMaterialInstance(0, miBaseColor1001);
        entity->SetMaterialInstance(1, miBaseColor1007);
        entity->SetMaterialInstance(2, miBaseColor1006);
        entity->SetMaterialInstance(3, miBaseColor1006);
        entity->SetMaterialInstance(4, miBaseColor1006);
        entity->SetMaterialInstance(5, miBaseColor1005);
        entity->SetMaterialInstance(6, miBaseColor1005);
        entity->SetMaterialInstance(7, miBaseColor1004);
        entity->SetMaterialInstance(8, miBaseColor1008);
        entity->SetMaterialInstance(9, miBaseColor1002);
        entity->SetMaterialInstance(10, miBaseColor1003);
        entity->SetMaterialInstance(11, miBaseColor1006);

        //AlcUUID te;
        //AlcMaterialInstance* mi;
        //LoadMaterialInstance("./Game/assets/MI_BaseColor.1001.AlcAsset", &mi, &te);

    }

    void CreateTextures()
    {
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
            desc.access = AlcCpuAccess::Private;
            texture2 = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            texture2View = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, texture2.get()));
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::D32_Float;
            desc.width = 8192;
            desc.height = 8192;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::DepthStencil | AlcTextureUsage::ShaderRead;
            desc.access = AlcCpuAccess::Private;
            frameResources.shadowMap = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::D32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            frameResources.shadowMapView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.shadowMap.get()));
        }

    }

    void CreateCubemaps()
    {
        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            desc.width = 256;
            desc.height = 256;
            desc.depth = 1;
            desc.arraySize = 6;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 6;
            desc.usage = AlcTextureUsage::ShaderRead | AlcTextureUsage::ShaderWrite | AlcTextureUsage::RenderTarget;
            desc.access = AlcCpuAccess::Private;
            frameResources.cubeMap = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewTypeCube;
            viewDesc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = desc.mipmapLevelCount;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 6;
            frameResources.cubeMapView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.cubeMap.get()));

            for (int i = 0; i < desc.mipmapLevelCount; i++)
            {
                AlcTextureViewDesc viewDesc2;
                viewDesc2.viewType = AlcTextureViewDesc::TextureViewType2DArray;
                viewDesc2.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
                viewDesc2.baseMipLevel = i;
                viewDesc2.mipCount = 1;
                viewDesc2.baseArrayLayer = 0;
                viewDesc2.arraySize = 6;
                frameResources.cubeMapViewMip[i] = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc2, frameResources.cubeMap.get()));
            }

            for (int i = 0; i < 6; i++)
            {
                AlcTextureViewDesc viewDesc2;
                viewDesc2.viewType = AlcTextureViewDesc::TextureViewType2D;
                viewDesc2.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
                viewDesc2.baseMipLevel = 0;
                viewDesc2.mipCount = 1;
                viewDesc2.baseArrayLayer = i;
                viewDesc2.arraySize = 1;
                frameResources.cubeMapViewRT[i] = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc2, frameResources.cubeMap.get()));
            }
        }

        {
            AlcTextureDesc desc;
            desc.type = AlcTextureDesc::TextureType2D;
            desc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            desc.width = 8;
            desc.height = 8;
            desc.depth = 1;
            desc.arraySize = 6;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::ShaderRead | AlcTextureUsage::ShaderWrite;
            desc.access = AlcCpuAccess::Private;
            frameResources.cubeMapIrradiance = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));


            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewTypeCube;
            viewDesc.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 6;
            frameResources.cubeMapIrradianceView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.cubeMapIrradiance.get()));

            AlcTextureViewDesc viewDesc2;
            viewDesc2.viewType = AlcTextureViewDesc::TextureViewType2DArray;
            viewDesc2.pixelFormat = AlcPixelFormat::R32G32B32A32_Float;
            viewDesc2.baseMipLevel = 0;
            viewDesc2.mipCount = 1;
            viewDesc2.baseArrayLayer = 0;
            viewDesc2.arraySize = 6;
            frameResources.cubeMapIrradianceView2 = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc2, frameResources.cubeMapIrradiance.get()));

        }

        cubemapViewMatrices[0] = alc::lookAt(alc::vec3(0, 0, 0), alc::vec3(1, 0, 0), alc::vec3(0, 1, 0));
        cubemapViewMatrices[1] = alc::lookAt(alc::vec3(0, 0, 0), alc::vec3(-1, 0, 0), alc::vec3(0, 1, 0));
        cubemapViewMatrices[2] = alc::lookAt(alc::vec3(0, 0, 0), alc::vec3(0, 1, 0), alc::vec3(0, 0, -1));
        cubemapViewMatrices[3] = alc::lookAt(alc::vec3(0, 0, 0), alc::vec3(0, -1, 0), alc::vec3(0, 0, 1));
        cubemapViewMatrices[4] = alc::lookAt(alc::vec3(0, 0, 0), alc::vec3(0, 0, 1), alc::vec3(0, 1, 0));
        cubemapViewMatrices[5] = alc::lookAt(alc::vec3(0, 0, 0), alc::vec3(0, 0, -1), alc::vec3(0, 1, 0));
    }

    void RenderImGui()
    {
        AlcTextureDesc& desc = frameResources.gBuffer_Albedo.get()->GetDesc();

        ImGui::NewFrame();

        if (m_ShowImGui)
        {
            ImGui::Begin("Info");
            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);
            ImGui::Text("Rendering size %d x %d", desc.width, desc.height);
            ImGui::Text("Camera position x: %f, y: %f, z: %f", camera.GetPosition().x, camera.GetPosition().y, camera.GetPosition().z);
            ImGui::SliderFloat("Camera Speed", &camera.GetSpeed(), 0.0f, 24.0f);
            ImGui::SliderFloat("Camera FOV", &camera.GetFov(), 0.0f, 100.0f);
            ImGui::SliderFloat("Camera Exposure", &camera.GetExposure(), -10.0f, 10.0f);
            ImGui::SliderInt("Prefilter Sample Count", &prefilterSampleCount, 1, 4096);
            ImGui::SliderFloat("Specular", &specular, 0.0f, 0.5f);
            ImGui::Text("Light Direction");
            {
                static alc::vec2 value(0.5f, 0.5f);
                ImVec2 size(300, 200);
                ImGui::InvisibleButton("##2d", size);
                ImDrawList* draw = ImGui::GetWindowDrawList();
                ImVec2 p_min = ImGui::GetItemRectMin();
                ImVec2 p_max = ImGui::GetItemRectMax();
                // Draw plane
                draw->AddRectFilled(p_min, p_max, IM_COL32(40, 40, 40, 255));
                // Convert mouse position -> normalized [0,1] coordinates
                if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
                {
                    ImVec2 mouse = ImGui::GetIO().MousePos;

                    float x = (mouse.x - p_min.x) / size.x;
                    float y = (mouse.y - p_min.y) / size.y;

                    x = (x < 0.0f) ? 0.0f : (x > 1.0f) ? 1.0f : x;
                    y = (y < 0.0f) ? 0.0f : (y > 1.0f) ? 1.0f : y;

                    value.x = x;
                    value.y = y;

                    float yaw = value.x * 2.0f * M_PI;
                    float pitch = (value.y - 0.5f) * M_PI;

                    m_LightDirection.x = std::cos(pitch) * std::sin(-yaw);
                    m_LightDirection.y = std::sin(pitch);
                    m_LightDirection.z = std::cos(pitch) * std::cos(-yaw);
                }
                // Draw current value
                ImVec2 cursor(
                    p_min.x + value.x * size.x,
                    p_min.y + value.y * size.y
                );
                draw->AddCircleFilled(cursor, 5.0f, IM_COL32(255, 255, 255, 255));
            }
            ImGui::CollapsingHeader("Color Parameters");
            ImGui::ColorPicker4("Albedo", (float*)&colorParams.color);
            ImGui::SliderFloat("Roughness", &colorParams.params[0], 0.0f, 1.0f);
            ImGui::SliderFloat("Metallic", &colorParams.params[1], 0.0f, 1.0f);


            ImGui::End();

            ImGui::Begin("Resource Manager");


            static AlcUUID selectedItem;

            ImGui::Columns(3, "items_columns");

            ImGui::Text("UUID");
            ImGui::NextColumn();

            ImGui::Text("Type");
            ImGui::NextColumn();

            ImGui::Text("Filename");
            ImGui::NextColumn();

            ImGui::Separator();

            for (auto& item : AlcResourceManager::GetMap())
            {
                AlcUUID uuid = item.first;
                AlcResource* resource = item.second;

                bool selected = (selectedItem == uuid);

                std::stringstream ss;
                ss << std::hex << uuid;

                if (ImGui::Selectable(ss.str().c_str(), selected,
                    ImGuiSelectableFlags_SpanAllColumns))
                {
                    selectedItem = uuid;
                }
                ImGui::NextColumn();

                ImGui::Text("%s", ResourceTypeToString(resource->m_Type).c_str());
                ImGui::NextColumn();

                ImGui::Text("%s", resource->m_Filename.c_str());
                ImGui::NextColumn();

            }
            ImGui::End();


            static EntityId selectedEntity = {};

            // ============================================================
            // Entity list
            // ============================================================

            ImGui::Begin("Entities");

            for (auto& it : m_GameWorld.entities)
            {
                EntityId id = it.first;
                Entity* entity = it.second.get();

                if (!entity)
                    continue;

                std::string label =
                    "Entity " +
                    std::to_string(static_cast<uint64_t>(id));

                bool selected = (selectedEntity == id);

                if (ImGui::Selectable(label.c_str(), selected))
                {
                    selectedEntity = id;
                }
            }

            ImGui::End();


            // ============================================================
            // Entity inspector
            // ============================================================

            ImGui::Begin("Entity Inspector");

            auto it = m_GameWorld.entities.find(selectedEntity);

            if (it == m_GameWorld.entities.end() || !it->second)
            {
                ImGui::TextDisabled("No entity selected.");
            }
            else
            {
                Entity* entity = it->second.get();

                // --------------------------------------------------------
                // Type
                // --------------------------------------------------------

                const char* typeName = "None";

                switch (entity->GetType())
                {
                case Entity::Type::Mesh:        typeName = "Mesh"; break;
                case Entity::Type::SkinnedMesh: typeName = "Skinned Mesh"; break;
                case Entity::Type::Light:       typeName = "Light"; break;
                case Entity::Type::Camera:      typeName = "Camera"; break;
                case Entity::Type::None:        typeName = "None"; break;
                }

                ImGui::Text("Type: %s", typeName);

                ImGui::Separator();

                // --------------------------------------------------------
                // Transform
                // --------------------------------------------------------

                Transform& transform = entity->GetTransform();

                if (ImGui::CollapsingHeader(
                    "Transform",
                    ImGuiTreeNodeFlags_DefaultOpen))
                {
                    // Position
                    {
                        alc::vec3& pos = transform.GetPosition();

                        float value[3] =
                        {
                            pos.x,
                            pos.y,
                            pos.z
                        };

                        if (ImGui::DragFloat3(
                            "Position",
                            value,
                            0.1f))
                        {
                            pos.x = value[0];
                            pos.y = value[1];
                            pos.z = value[2];

                            // Mark dirty here if needed.
                        }
                    }

                    // Rotation
                    {
                        alc::quat& rot = transform.GetRotation();

                        float value[4] =
                        {
                            rot.x,
                            rot.y,
                            rot.z,
                            rot.w
                        };

                        if (ImGui::DragFloat4(
                            "Rotation",
                            value,
                            0.01f))
                        {
                            rot.x = value[0];
                            rot.y = value[1];
                            rot.z = value[2];
                            rot.w = value[3];

                            // Normalize if your quat type supports it.
                        }
                    }

                    // Scale
                    {
                        alc::vec3& scale = transform.GetScale();

                        float value[3] =
                        {
                            scale.x,
                            scale.y,
                            scale.z
                        };

                        if (ImGui::DragFloat3(
                            "Scale",
                            value,
                            0.01f))
                        {
                            scale.x = value[0];
                            scale.y = value[1];
                            scale.z = value[2];

                            // Mark dirty here if needed.
                        }
                    }
                }
            }

            ImGui::End();


        }
        ImGui::Render();
       
    }

    void LoadAllAssets(AlcGraphicsDevice* device)
    {
        std::vector<std::string> files = Platform::GetDirectoryFiles("./Game/assets/");
        
        for (std::string filename : files)
        {
            if (filename == "." || filename == ".." ) continue;

			filename = "./Game/assets/" + filename;

            FILE* file = fopen(filename.c_str(), "rb");
            if (!file)
                continue;

            AlcFileHeader header;
            fread(&header, sizeof(AlcFileHeader), 1, file);

            fclose(file);

            if (header.magic != 0x31434C41)
                continue;

            AlcUUID uuid;

            switch (header.type)
            {
            case AlcFileType::MESH:
                AlcMesh* mesh;
                LoadMesh(filename, &mesh, &uuid, device);
				mesh->m_Filename = filename;
                AlcResourceManager::AddResource(uuid, mesh);
                break;
            case AlcFileType::SKINNED_MESH:
                AlcMeshSkinned* smesh;
                LoadSkinnedMesh(filename, &smesh, &uuid, device);
                smesh->m_Filename = filename;
                AlcResourceManager::AddResource(uuid, smesh);
                break;
            case AlcFileType::TEXTURE:
                AlcTexture2D* texture;
                LoadTexture(filename, &texture, &uuid, device);
                texture->m_Filename = filename;
                AlcResourceManager::AddResource(uuid, texture);
                break;
            case AlcFileType::ANIMATION:
                AlcAnimation* anim;
                LoadAnimation(filename, &anim, &uuid);
                anim->m_Filename = filename;
                AlcResourceManager::AddResource(uuid, anim);
                break;
            case AlcFileType::MATERIAL:
                AlcMaterial* mat;
                LoadMaterial(filename, &mat, &uuid, device);
                mat->m_Filename = filename;
                AlcResourceManager::AddResource(uuid, mat);
                break;
            }

            std::stringstream ss;
            ss << filename << " loaded. UUID: " << std::hex << uuid << "\n";
			printf(ss.str().c_str());

        }
    }
};

int alc_main() 
{
    GameApp app;
    Application::Run(app);
    return 0;
}
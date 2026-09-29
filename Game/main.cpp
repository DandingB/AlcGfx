#define NOMINMAX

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
#include <array>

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

static constexpr int CSM_CASCADE_COUNT = 3;

struct CascadedShadowData
{
    std::array<alc::mat4, CSM_CASCADE_COUNT> lightView;
    std::array<alc::mat4, CSM_CASCADE_COUNT> lightProj;

    // Camera-space depth at which each cascade ends.
    std::array<float, CSM_CASCADE_COUNT> splitDepth;
};


static void CalculateCSM(
    const alc::mat4& cameraView,
    const alc::mat4& cameraProj,
    float nearZ,
    float farZ,
    const alc::vec3& lightDirection,
    CascadedShadowData& outCSM)
{
    constexpr float splitLambda = 0.75f;

    // How far outside the camera frustum we allow shadow casters.
    constexpr float shadowCasterPadding = 100.0f;


    // ============================================================
    // 1. Get the camera frustum's 8 WORLD SPACE corners
    // ============================================================

    const alc::mat4 invViewProj = alc::inverse(cameraProj * cameraView);

    std::array<alc::vec3, 4> nearCorners;
    std::array<alc::vec3, 4> farCorners;

    const float ndcX[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
    const float ndcY[4] = { -1.0f, -1.0f, 1.0f, 1.0f };

    for (int i = 0; i < 4; ++i)
    {
        {
            alc::vec4 p = invViewProj *  alc::vec4(ndcX[i], ndcY[i], 0.0f, 1.0f);
            p /= p.w;
            nearCorners[i] = alc::vec3(p.x, p.y, p.z);
        }

        {
            alc::vec4 p = invViewProj * alc::vec4( ndcX[i], ndcY[i], 1.0f, 1.0f);
            p /= p.w;
            farCorners[i] = alc::vec3(p.x, p.y, p.z);
        }
    }


    // ============================================================
    // 2. Calculate practical cascade splits
    // ============================================================

    std::array<float, CSM_CASCADE_COUNT> splits;

    for (int i = 0; i < CSM_CASCADE_COUNT; ++i)
    {
        const float p = float(i + 1) / float(CSM_CASCADE_COUNT);

        // Uniform split
        const float uniformSplit = nearZ + (farZ - nearZ) * p;

        // Logarithmic split
        const float logarithmicSplit = nearZ * std::pow(farZ / nearZ, p);

        // Practical split
        splits[i] = uniformSplit * (1.0f - splitLambda) + logarithmicSplit * splitLambda;

        outCSM.splitDepth[i] = splits[i];
    }


    // ============================================================
    // 3. Build each cascade
    // ============================================================

    float previousSplit = nearZ;

    alc::vec3 lightDir = alc::normalize(lightDirection);

    for (int cascade = 0; cascade < CSM_CASCADE_COUNT; ++cascade)
    {
        const float cascadeNear = previousSplit;
        const float cascadeFar = splits[cascade];
        previousSplit = cascadeFar;

        // ========================================================
        // 3a. Calculate the 8 corners of this frustum slice
        // ========================================================

        const float nearRatio = (cascadeNear - nearZ) / (farZ - nearZ);
        const float farRatio = (cascadeFar - nearZ) / (farZ - nearZ);

        std::array<alc::vec3, 8> corners;

        for (int i = 0; i < 4; ++i)
        {
            // Four corners on cascade near plane
            corners[i] =  nearCorners[i] + (farCorners[i] - nearCorners[i]) * nearRatio;

            // Four corners on cascade far plane
            corners[i + 4] = nearCorners[i] + (farCorners[i] - nearCorners[i]) * farRatio;
        }


        // ========================================================
        // 3b. Calculate center of the cascade
        // ========================================================

        alc::vec3 center(0.0f);

        for (const auto& corner : corners)
            center += corner;

        center /= 8.0f;

        // ========================================================
        // 3c. Calculate radius
        //
        // Using a sphere instead of a tight X/Y box makes the
        // cascade significantly more stable as the camera moves.
        // ========================================================

        float radius = 0.0f;

        for (const auto& corner : corners)
        {
            radius = std::max(radius, alc::length(corner - center));
        }


        // ========================================================
        // 3d. Build light camera
        // ========================================================

        const float lightDistance = radius + shadowCasterPadding + 1.0f;
        const alc::vec3 lightPosition = center - lightDir * lightDistance;


        // lookAt becomes unstable when forward and up are nearly
        // parallel.
        alc::vec3 up(0.0f, 1.0f, 0.0f);

        if (std::abs(alc::dot(lightDir, up)) > 0.99f)
        {
            up =  alc::vec3(0.0f, 0.0f, 1.0f);
        }

        alc::mat4 lightView = alc::lookAt(lightPosition, center, up);

        // ========================================================
        // 3e. Transform cascade corners into LIGHT SPACE
        // ========================================================

        alc::vec3 minBounds(FLT_MAX, FLT_MAX, FLT_MAX);
        alc::vec3 maxBounds(-FLT_MAX, -FLT_MAX, -FLT_MAX);

        for (const auto& corner : corners)
        {
            const alc::vec4 p = lightView * alc::vec4(corner.x, corner.y, corner.z, 1.0f);
            const alc::vec3 lightSpacePos(p.x, p.y, p.z);

            minBounds.x = std::min(minBounds.x, lightSpacePos.x);
            minBounds.y = std::min(minBounds.y, lightSpacePos.y);
            minBounds.z = std::min(minBounds.z, lightSpacePos.z);
            maxBounds.x = std::max(maxBounds.x, lightSpacePos.x);
            maxBounds.y = std::max(maxBounds.y, lightSpacePos.y);
            maxBounds.z = std::max(maxBounds.z, lightSpacePos.z);
        }


        // ========================================================
        // 3f. Create light orthographic projection
        //
        // RH camera:
        //
        //       light
        //         |
        //         | looking toward -Z
        //         v
        //
        // Visible objects have negative light-space Z.
        //
        // So convert:
        //
        //   maxBounds.z -> nearest positive depth
        //   minBounds.z -> farthest positive depth
        // ========================================================

        const float lightNear = -maxBounds.z - shadowCasterPadding;
        const float lightFar = -minBounds.z + shadowCasterPadding;

        alc::mat4 lightProj = alc::orthographic( minBounds.x, maxBounds.x, minBounds.y, maxBounds.y, lightNear, lightFar);

        // ========================================================
        // 3g. Store
        // ========================================================

        outCSM.lightView[cascade] = lightView;
        outCSM.lightProj[cascade] = lightProj;
    }
}


static float specular = 0.04f;
static alc::vec4 subsurface = { 0.9f , 0.6 , 0.9 , 0.077 };


struct FrameResources
{
    // Textures
    std::unique_ptr<AlcTexture> depthBuffer;
    std::unique_ptr<AlcTexture> gBuffer_Albedo;
    std::unique_ptr<AlcTexture> gBuffer_Normal;
    std::unique_ptr<AlcTexture> gBuffer_WorldPos;
    std::unique_ptr<AlcTexture> gBuffer_Subsurface;
    std::unique_ptr<AlcTexture> shadowMap;
    std::unique_ptr<AlcTexture> cubeMap;
    std::unique_ptr<AlcTexture> cubeMapIrradiance;
    std::unique_ptr<AlcTexture> final;
    std::unique_ptr<AlcTexture> sceneRadiance;      // Diffuse surface radiance, the light source for next frame's GI
    std::unique_ptr<AlcTexture> giTrace;            // Half resolution GI buffers
    std::unique_ptr<AlcTexture> giHistory[2];
    std::unique_ptr<AlcTexture> giMeta[2];
    std::unique_ptr<AlcTexture> giDenoise[2];

	//Texture Views
    std::unique_ptr<AlcTextureView> depthBufferView;
    std::unique_ptr<AlcTextureView> gBuffer_AlbedoView;
    std::unique_ptr<AlcTextureView> gBuffer_NormalView;
    std::unique_ptr<AlcTextureView> gBuffer_WorldPosView;
    std::unique_ptr<AlcTextureView> gBuffer_SubsurfaceView;
    std::unique_ptr<AlcTextureView> shadowMapView[CSM_CASCADE_COUNT];
    std::unique_ptr<AlcTextureView> shadowMapViewArray;
    std::unique_ptr<AlcTextureView> cubeMapView;
    std::unique_ptr<AlcTextureView> cubeMapViewMip[10];
    std::unique_ptr<AlcTextureView> cubeMapViewRT[6];
    std::unique_ptr<AlcTextureView> cubeMapIrradianceView;
    std::unique_ptr<AlcTextureView> cubeMapIrradianceView2;
    std::unique_ptr<AlcTextureView> finalView;
    std::unique_ptr<AlcTextureView> sceneRadianceView;
    std::unique_ptr<AlcTextureView> giTraceView;
    std::unique_ptr<AlcTextureView> giHistoryView[2];
    std::unique_ptr<AlcTextureView> giMetaView[2];
    std::unique_ptr<AlcTextureView> giDenoiseView[2];

    AlcTextureView* giResultView;

	AlcTextureView* gBufferViews[6];
};

// Must match the GIConstants cbuffer in GI_Common.hlsli
struct GIConstants
{
    alc::mat4 viewProj;
    alc::mat4 prevViewProj;
    alc::vec4 cameraPosition;   // w: frame index
    alc::vec4 resolution;       // xy: full resolution, zw: GI resolution
    alc::vec4 traceParams;      // x: rays per pixel, y: max ray distance, z: thickness, w: scene radiance valid
    alc::vec4 filterParams;     // x: history valid, y: max history length, z: a-trous step size, w: unused
};

struct GISettings
{
    bool  enabled = true;
    int   raysPerPixel = 1;
    float maxRayDistance = 8.0f;
    float thickness = 0.35f;
    float intensity = 1.0f;
    int   maxHistory = 32;
    int   denoiseIterations = 3;
    float specularOcclusion = 1.0f;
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
    std::unique_ptr<AlcPipelineState> pi_GITrace;
    std::unique_ptr<AlcPipelineState> pi_GITemporal;
    std::unique_ptr<AlcPipelineState> pi_GIDenoise;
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

    int drawCount[4];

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

    GISettings   m_GI;
    alc::mat4    m_PrevViewProj;
    uint32_t     m_FrameCount = 0;
    uint32_t     m_GIHistoryIndex = 0;
    bool         m_GIResourcesFresh = true;     // Newly created, still in the Common state
    bool         m_GIHistoryValid = false;
    bool         m_SceneRadianceValid = false;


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
            m_BufferSelection = ++m_BufferSelection % 6;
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
        astronaut1->SetDetailLevel(2);
        alc::vec3& scale = astronaut1->GetTransform().GetScale();
        scale *= 0.01;
        alc::AABB& astroAABB = astronaut1->GetLocalAABB();
        astroAABB.center = alc::vec3(0, 100, 0);
        astroAABB.extents = alc::vec3(30, 60, 30);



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
        
        

        MeshEntity* sphere1 = m_GameWorld.CreateEntity<MeshEntity>(mesh_Sphere);
        alc::vec3& pos = sphere1->GetTransform().GetPosition();
        pos += alc::vec3(2, 1, 0);
        sphere1->SetMaterialInstance(0, mi_Color);



        {
            MeshEntity* ground1 = m_GameWorld.CreateEntity<MeshEntity>(mesh_MarsGround);

            mi_MarsGround = AlcUUID();
            AlcMaterialInstance* materialInstance2 = new AlcMaterialInstance(m_Parallax);
            materialInstance2->AddTexture(AlcUUID(0x5903c0d87d6d3203));
            materialInstance2->AddTexture(AlcUUID(0x2fba5d9579d2f3e6));
            materialInstance2->AddTexture(AlcUUID(0x239526e34d1f70fa));
            materialInstance2->AddData(&camera.GetPosition(), sizeof(alc::vec3));
            AlcResourceManager::AddResource(mi_MarsGround, materialInstance2);
            ground1->SetMaterialInstance(0, mi_MarsGround);
        }

        std::random_device dev;
        std::mt19937 rng(dev());
        std::uniform_int_distribution<std::mt19937::result_type> dist20(1, 100);
        std::uniform_int_distribution<std::mt19937::result_type> dist10(1, 10);


        {
            AlcUUID mi_Fern = AlcUUID();
            AlcMaterialInstance* materialInstanceFern = new AlcMaterialInstance(m_Foliage);
            materialInstanceFern->AddTexture(AlcUUID(0xe76b6fad6720f67));
            materialInstanceFern->AddTexture(AlcUUID(0x480782a166663a3));
            AlcResourceManager::AddResource(mi_Fern, materialInstanceFern);



            for (int i = 0; i < 500; i++)
            {
                int ran1 = dist20(rng);
                int ran2 = dist20(rng);
                float ran3 = (float)dist10(rng);

                MeshEntity* fern1 = m_GameWorld.CreateEntity<MeshEntity>(AlcUUID(0xa3b19c8660e4aba4));
                fern1->SetMaterialInstance(0, mi_Fern);
                fern1->SetDetailLevel(1);

                alc::vec3& pos1 = fern1->GetTransform().GetPosition();
                alc::vec3& scale1 = fern1->GetTransform().GetScale();
                alc::quat& roation = fern1->GetTransform().GetRotation();
                pos1 += alc::vec3((float)ran1 - 50, 0, (float)ran2 - 50);
                scale1 *= (ran3 / 500) + 0.1;
                roation = alc::quat::from_axis_angle(alc::vec3(0, 1, 0), ran3);

            }

        }



        {
            AlcUUID mi_Rock = AlcUUID();
            AlcMaterialInstance* materialInstance2 = new AlcMaterialInstance(m_Standard);
            materialInstance2->AddTexture(AlcUUID(0x7e29f9783da01a12));
            materialInstance2->AddTexture(AlcUUID(0x6aa1c8c66f261113));
            materialInstance2->AddTexture(AlcUUID(0x70e479a13dd28413));
            AlcResourceManager::AddResource(mi_Rock, materialInstance2);



            for (int i = 0; i < 250; i++)
            {
                int ran1 = dist20(rng);
                int ran2 = dist20(rng);
                float ran3 = (float)dist10(rng);


                MeshEntity* rock1 = m_GameWorld.CreateEntity<MeshEntity>(AlcUUID(0x73207fdb3885a961));
                rock1->SetMaterialInstance(0, mi_Rock);
                rock1->SetDetailLevel(0);

                alc::vec3& pos1 = rock1->GetTransform().GetPosition();
                alc::vec3& scale1 = rock1->GetTransform().GetScale();
                alc::quat& roation = rock1->GetTransform().GetRotation();
                pos1 += alc::vec3((float)ran1 - 50, 0, (float)ran2 - 50);
                roation = alc::quat::from_axis_angle(alc::vec3(0, 1, 0), ran3);
                scale1 *= (ran3 / 5000) + 0.01;
                roation = alc::quat::from_axis_angle(alc::vec3(0, 1, 0), ran3);
            }
        }

        {
            AlcUUID mi_Bark = AlcUUID();
            AlcMaterialInstance* materialInstance1 = new AlcMaterialInstance(m_Standard);
            materialInstance1->AddTexture(AlcUUID(0x8bf0d9e413aba0ec));
            materialInstance1->AddTexture(AlcUUID(0x947392491701f679));
            materialInstance1->AddTexture(AlcUUID(0x8e8f30410c9c00b4));
            AlcResourceManager::AddResource(mi_Bark, materialInstance1);

            AlcUUID mi_Leaves = AlcUUID();
            AlcMaterialInstance* materialInstance2 = new AlcMaterialInstance(m_Foliage);
            materialInstance2->AddTexture(AlcUUID(0x2ded5d53adf78173));
            materialInstance2->AddTexture(AlcUUID(0xa77d0d466476c5c9));
            AlcResourceManager::AddResource(mi_Leaves, materialInstance2);

            for (int i = 0; i < 500; i++)
            {
                int ran1 = dist20(rng);
                int ran2 = dist20(rng);
                float ran3 = (float)dist10(rng);


                MeshEntity* tree1 = m_GameWorld.CreateEntity<MeshEntity>(AlcUUID(0x97a95f2c776af821));
                alc::vec3& pos1 = tree1->GetTransform().GetPosition();
                alc::vec3& scale1 = tree1->GetTransform().GetScale();
                alc::quat& roation = tree1->GetTransform().GetRotation();
                pos1 += alc::vec3((float)ran1 - 50, 0, (float)ran2 - 50);
                scale1 *= 0.005;
                tree1->SetMaterialInstance(0, mi_Bark);
                tree1->SetMaterialInstance(1, mi_Leaves);
            }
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
        float farZ = 100.0f;

        alc::mat4 View = camera.GetViewMatrix();
        alc::mat4 Proj = alc::perspective(fov, aspectRatio, nearZ, farZ);

        CascadedShadowData csm;
        CalculateCSM(View, Proj, nearZ, farZ, m_LightDirection, csm);

        //alc::mat4 lightView = alc::lookAt(-m_LightDirection * 50.f, alc::vec3(0, 0, 0), alc::vec3(0, 1, 0));
        //alc::mat4 lightProj = alc::orthographic(-10.f, 10.f, -10.f, 10.f, 0.1f, 100.f);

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
		RenderPass_Cubemap(cmdBuffer12);

        AlcCommandBuffer* cmdBuffer2 = device->BeginCommandList();
        RenderPass_ShadowMap(cmdBuffer2, csm);

        AlcCommandBuffer* cmdBuffer3 = device->BeginCommandList();
		RenderPass_GBuffer(cmdBuffer3, View, Proj);

        AlcCommandBuffer* cmdBufferGI = device->BeginCommandList();
        RenderPass_GI(cmdBufferGI, Proj * View);

        AlcCommandBuffer* cmdBuffer4 = device->BeginCommandList();
		RenderPass_PBR(cmdBuffer4, View, Proj, csm);

        AlcCommandBuffer* cmdToSubmit[] = {cmdBuffer1, cmdBuffer12, cmdBuffer2, cmdBuffer3, cmdBufferGI, cmdBuffer4};
        device->SubmitFrame(cmdToSubmit, 6);

#ifdef _WIN32
        PIXEndEvent();
#endif

        m_PrevViewProj = Proj * View;
        m_SceneRadianceValid = true;
        m_FrameCount++;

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
            frameResources.gBuffer_Subsurface.reset();
     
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

    void RenderPass_Cubemap(AlcCommandBuffer* cmdBuffer)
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

            //for (uint32_t mipLevel = 1; mipLevel < cubeMapDesc.mipmapLevelCount; mipLevel++)
            static uint32_t mipLevel = 1;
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

                mipLevel = (mipLevel + 1) % cubeMapDesc.mipmapLevelCount;
            }
        }


		cmdBuffer->TransitionResource(frameResources.cubeMap.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
		cmdBuffer->TransitionResource(frameResources.cubeMapIrradiance.get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
	}

    void RenderPass_ShadowMap(AlcCommandBuffer* cmdBuffer, CascadedShadowData& csm)
    {

        for (int i = 0; i < CSM_CASCADE_COUNT; i++)
        {
            AlcCommandBuffer::RenderPassOptions options =
            {
                {
                },
                frameResources.shadowMapView[i].get(),
                true
            };

            cmdBuffer->BeginRenderPass(options);

            alc::Frustum frustum(csm.lightProj[i] * csm.lightView[i]);

            m_GameWorld.Render(frustum, csm.lightProj[i] * csm.lightView[i], 2-i, cmdBuffer);

            drawCount[i] = m_GameWorld.GetDrawCount();
            m_GameWorld.ResetDrawCount();
        }
    }

    void RenderPass_GBuffer(AlcCommandBuffer* cmdBuffer, alc::mat4& view, alc::mat4& proj)
    {
        cmdBuffer->TransitionResource(frameResources.gBuffer_Albedo.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.gBuffer_Normal.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.gBuffer_WorldPos.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.gBuffer_Subsurface.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);

        AlcCommandBuffer::RenderPassOptions options =
        {
            {
                frameResources.gBuffer_AlbedoView.get(),
                frameResources.gBuffer_NormalView.get(),
                frameResources.gBuffer_WorldPosView.get(),
                frameResources.gBuffer_SubsurfaceView.get(),
            },
            frameResources.depthBufferView.get(),
            true
        };

        cmdBuffer->BeginRenderPass(options);

        alc::Frustum frustum(proj * view);

        m_GameWorld.Render(frustum, proj * view, 3, cmdBuffer);

        drawCount[3] = m_GameWorld.GetDrawCount();
        m_GameWorld.ResetDrawCount();

        cmdBuffer->TransitionResource(frameResources.gBuffer_Albedo.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(frameResources.gBuffer_Normal.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(frameResources.gBuffer_WorldPos.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(frameResources.gBuffer_Subsurface.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
    }

    // Screen space diffuse global illumination, at half resolution:
    //   1. Trace:    one or more cosine distributed rays per pixel, marched against the G-buffer.
    //                Hits pick up last frame's surface radiance (multiple bounces over time),
    //                misses record sky visibility which scales the irradiance cube map.
    //   2. Temporal: reproject and accumulate with last frame's result.
    //   3. Denoise:  edge-aware a-trous filter iterations.
    void RenderPass_GI(AlcCommandBuffer* cmdBuffer, const alc::mat4& viewProj)
    {
        FrameResources& fr = frameResources;

        if (m_GIResourcesFresh)
        {
            AlcTexture* textures[] = {
                fr.sceneRadiance.get(), fr.giTrace.get(),
                fr.giHistory[0].get(), fr.giHistory[1].get(),
                fr.giMeta[0].get(), fr.giMeta[1].get(),
                fr.giDenoise[0].get(), fr.giDenoise[1].get(),
            };

            for (AlcTexture* texture : textures)
                cmdBuffer->TransitionResource(texture, AlcResourceState::Common, AlcResourceState::ShaderRead);

            m_GIResourcesFresh = false;
        }

        if (!m_GI.enabled)
        {
            m_GIHistoryValid = false;
            return;
        }

        const uint32_t cur = m_GIHistoryIndex;
        const uint32_t prev = cur ^ 1;

        const AlcTextureDesc& fullDesc = fr.sceneRadiance->GetDesc();
        const AlcTextureDesc& giDesc = fr.giTrace->GetDesc();
        const uint32_t groupsX = (giDesc.width + 7) / 8;
        const uint32_t groupsY = (giDesc.height + 7) / 8;

        GIConstants constants;
        constants.viewProj = viewProj;
        constants.prevViewProj = m_PrevViewProj;
        constants.cameraPosition = alc::vec4(camera.GetPosition().x, camera.GetPosition().y, camera.GetPosition().z, (float)(m_FrameCount % 65536));
        constants.resolution = alc::vec4((float)fullDesc.width, (float)fullDesc.height, (float)giDesc.width, (float)giDesc.height);
        constants.traceParams = alc::vec4((float)m_GI.raysPerPixel, m_GI.maxRayDistance, m_GI.thickness, m_SceneRadianceValid ? 1.0f : 0.0f);
        constants.filterParams = alc::vec4(m_GIHistoryValid ? 1.0f : 0.0f, (float)m_GI.maxHistory, 1.0f, 0.0f);

        // 1. Trace
        {
            cmdBuffer->TransitionResource(fr.giTrace.get(), AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);

            cmdBuffer->SetComputePipeline(pi_GITrace.get());
            cmdBuffer->BindDynamicBuffer(0, sizeof(constants), &constants);
            cmdBuffer->BindTexture(1, fr.gBuffer_NormalView.get());
            cmdBuffer->BindTexture(2, fr.gBuffer_WorldPosView.get());
            cmdBuffer->BindTexture(3, fr.sceneRadianceView.get());
            cmdBuffer->BindTexture(4, fr.giTraceView.get());
            cmdBuffer->Dispatch(groupsX, groupsY, 1);

            cmdBuffer->TransitionResource(fr.giTrace.get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
        }

        // 2. Temporal accumulation
        {
            cmdBuffer->TransitionResource(fr.giHistory[cur].get(), AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);
            cmdBuffer->TransitionResource(fr.giMeta[cur].get(), AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);

            cmdBuffer->SetComputePipeline(pi_GITemporal.get());
            cmdBuffer->BindDynamicBuffer(0, sizeof(constants), &constants);
            cmdBuffer->BindTexture(1, fr.giTraceView.get());
            cmdBuffer->BindTexture(2, fr.giHistoryView[prev].get());
            cmdBuffer->BindTexture(3, fr.giMetaView[prev].get());
            cmdBuffer->BindTexture(4, fr.gBuffer_NormalView.get());
            cmdBuffer->BindTexture(5, fr.gBuffer_WorldPosView.get());
            cmdBuffer->BindTexture(6, fr.giHistoryView[cur].get());
            cmdBuffer->BindTexture(7, fr.giMetaView[cur].get());
            cmdBuffer->Dispatch(groupsX, groupsY, 1);

            cmdBuffer->TransitionResource(fr.giHistory[cur].get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
            cmdBuffer->TransitionResource(fr.giMeta[cur].get(), AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);
        }

        // 3. Denoise, ping-ponging between the two denoise targets with a growing step size
        AlcTextureView* result = fr.giHistoryView[cur].get();

        for (int i = 0; i < m_GI.denoiseIterations; i++)
        {
            AlcTexture* target = fr.giDenoise[i % 2].get();
            AlcTextureView* targetView = fr.giDenoiseView[i % 2].get();

            constants.filterParams.z = (float)(1 << i);

            cmdBuffer->TransitionResource(target, AlcResourceState::ShaderRead, AlcResourceState::ShaderWrite);

            cmdBuffer->SetComputePipeline(pi_GIDenoise.get());
            cmdBuffer->BindDynamicBuffer(0, sizeof(constants), &constants);
            cmdBuffer->BindTexture(1, result);
            cmdBuffer->BindTexture(2, fr.gBuffer_NormalView.get());
            cmdBuffer->BindTexture(3, fr.gBuffer_WorldPosView.get());
            cmdBuffer->BindTexture(4, targetView);
            cmdBuffer->Dispatch(groupsX, groupsY, 1);

            cmdBuffer->TransitionResource(target, AlcResourceState::ShaderWrite, AlcResourceState::ShaderRead);

            result = targetView;
        }

        fr.giResultView = result;
        fr.gBufferViews[5] = result;

        m_GIHistoryIndex = prev;
        m_GIHistoryValid = true;
    }

    void RenderPass_PBR(AlcCommandBuffer* cmdBuffer, alc::mat4& view, alc::mat4& proj, CascadedShadowData& csm)
    {
        cmdBuffer->TransitionResource(frameResources.final.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);
        cmdBuffer->TransitionResource(frameResources.sceneRadiance.get(), AlcResourceState::ShaderRead, AlcResourceState::RenderTarget);

        AlcCommandBuffer::RenderPassOptions options =
        {
            { frameResources.finalView.get(), frameResources.sceneRadianceView.get() },
            nullptr,
            true
        };
        cmdBuffer->BeginRenderPass(options);
        cmdBuffer->SetGraphicsPipeline(pi_PBR.get());

        cmdBuffer->BindTexture(0, frameResources.gBuffer_AlbedoView.get());
        cmdBuffer->BindTexture(1, frameResources.gBuffer_NormalView.get());
        cmdBuffer->BindTexture(2, frameResources.gBuffer_WorldPosView.get());
        cmdBuffer->BindTexture(3, frameResources.gBuffer_SubsurfaceView.get());
        cmdBuffer->BindTexture(4, frameResources.shadowMapViewArray.get());
        cmdBuffer->BindTexture(5, frameResources.cubeMapView.get());
        cmdBuffer->BindTexture(6, frameResources.cubeMapIrradianceView.get());
        cmdBuffer->BindTexture(7, frameResources.depthBufferView.get());

		AlcTexture2D* bdrfLUT = (AlcTexture2D*)AlcResourceManager::GetResource(AlcUUID(0xe26a9df8bc079665));
        cmdBuffer->BindTexture(8, bdrfLUT->GetTextureView());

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
            alc::mat4 lightView[CSM_CASCADE_COUNT];
            alc::mat4 lightProj[CSM_CASCADE_COUNT];
            alc::vec4 exposure;
            alc::vec4 subs;
            alc::vec4 giParams;
        } data = {
            camera.GetPosition(),
            0,
            m_LightDirection,
            0,
            view,
            proj,
            alc::inverse(view),
            alc::inverse(proj),
            { csm.lightView[0], csm.lightView[1], csm.lightView[2] },
            { csm.lightProj[0], csm.lightProj[1], csm.lightProj[2] },
			alc::vec4(camera.GetExposure(),specular,0,0),
            subsurface,
            alc::vec4(m_GI.enabled ? 1.0f : 0.0f, m_GI.intensity, m_GI.specularOcclusion, 0),
        };

        cmdBuffer->BindDynamicBuffer(9, sizeof(data), &data);
        cmdBuffer->BindBuffer(10, computeWriteBuffer.get());
        cmdBuffer->BindTexture(11, frameResources.giResultView);

        //cmdBuffer->BindVertexBuffer(fullscreenQuad.get());
        cmdBuffer->Draw(3);


        cmdBuffer->TransitionResource(frameResources.final.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
        cmdBuffer->TransitionResource(frameResources.sceneRadiance.get(), AlcResourceState::RenderTarget, AlcResourceState::ShaderRead);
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
            desc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM;
            desc.width = width;
            desc.height = height;
            desc.depth = 1;
            desc.arraySize = 1;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
            desc.access = AlcCpuAccess::Private;
            frameResources.gBuffer_Subsurface = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            viewDesc.pixelFormat = AlcPixelFormat::R8G8B8A8_UNORM;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = 1;
            frameResources.gBuffer_SubsurfaceView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.gBuffer_Subsurface.get()));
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



        // Global illumination targets
        {
            FrameResources& fr = frameResources;

            const AlcTextureUsage rt = AlcTextureUsage::RenderTarget | AlcTextureUsage::ShaderRead;
            const AlcTextureUsage rw = AlcTextureUsage::ShaderWrite | AlcTextureUsage::ShaderRead;
            const uint32_t giWidth = (width + 1) / 2;
            const uint32_t giHeight = (height + 1) / 2;

            CreateTexture2D(width, height, AlcPixelFormat::R16G16B16A16_Float, rt, fr.sceneRadiance, fr.sceneRadianceView);
            CreateTexture2D(giWidth, giHeight, AlcPixelFormat::R16G16B16A16_Float, rw, fr.giTrace, fr.giTraceView);

            for (int i = 0; i < 2; i++)
            {
                CreateTexture2D(giWidth, giHeight, AlcPixelFormat::R16G16B16A16_Float, rw, fr.giHistory[i], fr.giHistoryView[i]);
                CreateTexture2D(giWidth, giHeight, AlcPixelFormat::R16G16B16A16_Float, rw, fr.giMeta[i], fr.giMetaView[i]);
                CreateTexture2D(giWidth, giHeight, AlcPixelFormat::R16G16B16A16_Float, rw, fr.giDenoise[i], fr.giDenoiseView[i]);
            }

            fr.giResultView = fr.giTraceView.get();

            m_GIResourcesFresh = true;
            m_GIHistoryValid = false;
            m_SceneRadianceValid = false;
        }

        frameResources.gBufferViews[0] = frameResources.finalView.get();
		frameResources.gBufferViews[1] = frameResources.gBuffer_AlbedoView.get();
		frameResources.gBufferViews[2] = frameResources.gBuffer_NormalView.get();
		frameResources.gBufferViews[3] = frameResources.gBuffer_WorldPosView.get();
		frameResources.gBufferViews[4] = frameResources.gBuffer_SubsurfaceView.get();
		frameResources.gBufferViews[5] = frameResources.giResultView;
    }

    void CreateTexture2D(uint32_t width, uint32_t height, AlcPixelFormat format, AlcTextureUsage usage,
        std::unique_ptr<AlcTexture>& outTexture, std::unique_ptr<AlcTextureView>& outView)
    {
        AlcTextureDesc desc;
        desc.type = AlcTextureDesc::TextureType2D;
        desc.pixelFormat = format;
        desc.width = width;
        desc.height = height;
        desc.depth = 1;
        desc.arraySize = 1;
        desc.sampleCount = 1;
        desc.mipmapLevelCount = 1;
        desc.usage = usage;
        desc.access = AlcCpuAccess::Private;
        outTexture = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

        AlcTextureViewDesc viewDesc;
        viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
        viewDesc.pixelFormat = format;
        viewDesc.baseMipLevel = 0;
        viewDesc.mipCount = 1;
        viewDesc.baseArrayLayer = 0;
        viewDesc.arraySize = 1;
        outView = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, outTexture.get()));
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
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 8 },
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Pixel, 0 },
                { AlcBindingType::Buffer, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 9 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, 10 },
            };
            pipelineDesc.renderTargets =
            {
                { AlcPixelFormat::R32G32B32A32_Float, false },
                { AlcPixelFormat::R16G16B16A16_Float, false },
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

        // Global illumination pipeline states
        // Texture registers are unique across t# and u#, they share one index space on Metal.
        {
            AlcShader cs1("_BUILD/shaders/GI_TraceCS.shaderbin");
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 0 },   // G-buffer normal
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 1 },   // G-buffer world position
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 2 },   // Previous frame scene radiance
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 3 },  // Trace output
            };

            pi_GITrace = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
        }

        {
            AlcShader cs1("_BUILD/shaders/GI_TemporalCS.shaderbin");
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 0 },   // Trace
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 1 },   // Previous history
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 2 },   // Previous history metadata
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 3 },   // G-buffer normal
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 4 },   // G-buffer world position
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 5 },  // History output
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 6 },  // Metadata output
            };

            pi_GITemporal = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
        }

        {
            AlcShader cs1("_BUILD/shaders/GI_DenoiseCS.shaderbin");
            AlcBindingLayout computeBindingLayout =
            {
                { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Compute, 0 },
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 0 },   // Input
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 1 },   // G-buffer normal
                { AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Compute, 2 },   // G-buffer world position
                { AlcBindingType::Texture, AlcBindingUsage::ShaderWrite, AlcShaderStage::Compute, 3 },  // Output
            };

            pi_GIDenoise = std::unique_ptr<AlcPipelineState>(device->CreateComputePipelineState(computeBindingLayout, &cs1));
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
            desc.width = 4096;
            desc.height = 4096;
            desc.depth = 1;
            desc.arraySize = CSM_CASCADE_COUNT;
            desc.sampleCount = 1;
            desc.mipmapLevelCount = 1;
            desc.usage = AlcTextureUsage::DepthStencil | AlcTextureUsage::ShaderRead;
            desc.access = AlcCpuAccess::Private;
            frameResources.shadowMap = std::unique_ptr<AlcTexture>(device->CreateTexture(desc));

            AlcTextureViewDesc viewDesc;
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2DArray;
            viewDesc.pixelFormat = AlcPixelFormat::D32_Float;
            viewDesc.baseMipLevel = 0;
            viewDesc.mipCount = 1;
            viewDesc.baseArrayLayer = 0;
            viewDesc.arraySize = CSM_CASCADE_COUNT;
            frameResources.shadowMapViewArray = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.shadowMap.get()));
            viewDesc.viewType = AlcTextureViewDesc::TextureViewType2D;
            for (int i = 0; i < CSM_CASCADE_COUNT; i++)
            {
                viewDesc.baseArrayLayer = i;
                frameResources.shadowMapView[i] = std::unique_ptr<AlcTextureView>(device->CreateTextureView(viewDesc, frameResources.shadowMap.get()));
            }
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
            ImGui::Text("Draw count shadowmap 0 %d", drawCount[0]);
            ImGui::Text("Draw count shadowmap 1 %d", drawCount[1]);
            ImGui::Text("Draw count shadowmap 2 %d", drawCount[2]);
            ImGui::Text("Draw count gbuffer %d", drawCount[3]);
            ImGui::Text("Draw count %d", drawCount[0]+drawCount[1]+drawCount[2]+drawCount[3]);
            ImGui::SliderFloat("Camera Speed", &camera.GetSpeed(), 0.0f, 24.0f);
            ImGui::SliderFloat("Camera FOV", &camera.GetFov(), 0.0f, 100.0f);
            ImGui::SliderFloat("Camera Exposure", &camera.GetExposure(), -10.0f, 10.0f);
            ImGui::SliderInt("Prefilter Sample Count", &prefilterSampleCount, 1, 4096);
            ImGui::SliderFloat("Specular", &specular, 0.0f, 1.5f);
            ImGui::SliderFloat("SS irradiance", &subsurface.x, 0.0f, 100.f);
            ImGui::SliderFloat("SS Scale", &subsurface.y, 0.0f, 1.5f);
            ImGui::SliderFloat("SS SubAmbient", &subsurface.z, 0.0f, 1.5f);
            ImGui::SliderFloat("SS thickness", &subsurface.w, 0.0f, 1.5f);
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
            if (ImGui::CollapsingHeader("Global Illumination", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::Checkbox("Enable GI", &m_GI.enabled);
                ImGui::SliderFloat("Bounce Intensity", &m_GI.intensity, 0.0f, 4.0f);
                ImGui::SliderFloat("Specular Occlusion", &m_GI.specularOcclusion, 0.0f, 1.0f);
                ImGui::SliderInt("Rays Per Pixel", &m_GI.raysPerPixel, 1, 8);
                ImGui::SliderFloat("Max Ray Distance", &m_GI.maxRayDistance, 0.5f, 30.0f);
                ImGui::SliderFloat("Thickness", &m_GI.thickness, 0.01f, 2.0f);
                ImGui::SliderInt("Max History", &m_GI.maxHistory, 1, 128);
                ImGui::SliderInt("Denoise Iterations", &m_GI.denoiseIterations, 0, 5);
                ImGui::TextDisabled("Press E to cycle buffers, the 6th view shows GI");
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

                            transform.Invalidate();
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

                            transform.Invalidate();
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

                            transform.Invalidate();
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
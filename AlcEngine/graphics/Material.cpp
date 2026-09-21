#include "Material.h"

#ifdef _WIN32
#include <Windows.h>
#include <pix3.h>
#endif

const AlcBindingLayout vertexBindingLayout = 
{
    { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Vertex, 0 }, // MVP matricies
    { AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Vertex, 1 }, // Bone data
};



AlcMaterial::AlcMaterial(const AlcMaterialDesc& desc, AlcGraphicsDevice* device)
{
    m_ConstantTextureReferences = desc.constantTextures;
    m_Parameters = desc.parameters;

    AlcBindingLayout bindings = vertexBindingLayout;

    // Pixel shader registers only
    uint32_t textureRegisterCount = 0;
    uint32_t bufferRegisterCount = 0;

    for (int i = 0; i < m_ConstantTextureReferences.size(); i++)
    {
        bindings.push_back({ AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, textureRegisterCount++ });
    }

    for (uint32_t i = 0; i < m_Parameters.size(); i++)
    {
        if (m_Parameters[i].type == ParamType::Texture)
            bindings.push_back({ AlcBindingType::Texture, AlcBindingUsage::ShaderRead, AlcShaderStage::Pixel, textureRegisterCount++ });
        else if (m_Parameters[i].type == ParamType::Buffer)
            bindings.push_back({ AlcBindingType::Buffer, AlcBindingUsage::Uniform, AlcShaderStage::Pixel, bufferRegisterCount++ });
    }

    AlcSampler sampler1 = {};
    sampler1.maxAnisotropy = 8;

    AlcRenderTargets renderTargets =
    {
        { AlcPixelFormat::R8G8B8A8_UNORM, false },
        { AlcPixelFormat::R32G32B32A32_Float, false },
        { AlcPixelFormat::R32G32B32A32_Float, false },
        { AlcPixelFormat::R8G8B8A8_UNORM, false },
    };

    {
        AlcShader vs1("_BUILD/shaders/MeshSkinnedVS.shaderbin");

        AlcGraphicsPipelineDesc pipelineDesc = {};
        pipelineDesc.inputLayout =
        {
            { "POSITION", Float3 },
            { "TEXCOORD", Float2 },
            { "NORMAL", Float3 },
            { "TANGENT", Float3 },
            { "BONEINDEX", Int4 },
            { "BONEWEIGHTS", Float4 },
        };
        pipelineDesc.bindingLayout = bindings;
        pipelineDesc.renderTargets = renderTargets;
        pipelineDesc.windingOrder = AlcFrontFace::CounterClockwise;
        pipelineDesc.cullMode = desc.twoSided ? AlcCullMode::None : AlcCullMode::Back;
        pipelineDesc.depthStencil = true;
        pipelineDesc.vertexShader = &vs1;
        pipelineDesc.pixelShader = desc.pixelShader;
        pipelineDesc.staticSamplers = {
            sampler1
        };

        m_SkinnedPipelineState = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
    }

    bindings.erase(std::next(bindings.begin()));

    {
        AlcShader vs1("_BUILD/shaders/MeshStaticVS.shaderbin");

        AlcGraphicsPipelineDesc pipelineDesc = {};
        pipelineDesc.inputLayout =
        {
            { "POSITION", Float3 },
            { "TEXCOORD", Float2 },
            { "NORMAL", Float3 },
            { "TANGENT", Float3 },
        };
        pipelineDesc.bindingLayout = bindings;
        pipelineDesc.renderTargets = renderTargets;
        pipelineDesc.windingOrder = AlcFrontFace::CounterClockwise;
        pipelineDesc.cullMode = desc.twoSided ? AlcCullMode::None : AlcCullMode::Back;
        pipelineDesc.depthStencil = true;
        pipelineDesc.vertexShader = &vs1;
        pipelineDesc.pixelShader = desc.pixelShader;
        pipelineDesc.staticSamplers = {
            sampler1
        };

        m_StaticPipelineState = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
    }
    

    m_Type = AlcResourceType::Material;
}

AlcMaterial::~AlcMaterial()
{
}

void AlcMaterial::BindMaterial(AlcCommandBuffer* commandList, AlcVertexType vertexType)
{
#ifdef _WIN32
    PIXBeginEvent(PIX_COLOR_DEFAULT, L"AlcMaterial::BindMaterial");
#endif
    switch (vertexType)
    {
    case AlcVertexType::Mesh_Static:
        commandList->SetGraphicsPipeline(m_StaticPipelineState.get());
        break;
    case AlcVertexType::Mesh_Skinned:
        commandList->SetGraphicsPipeline(m_SkinnedPipelineState.get());
        break;
    case AlcVertexType::Mesh_Custom:
        break;
    }

    size_t bindingIndex = vertexBindingLayout.size();

    // Bind constant texture references
    for (AlcUUID& textureId : m_ConstantTextureReferences)
    {
        AlcTexture2D* texture = static_cast<AlcTexture2D*>(AlcResourceManager::GetResource(textureId));
        commandList->BindTexture(bindingIndex, texture->GetTextureView());

        bindingIndex++;
    }

#ifdef _WIN32
    PIXEndEvent();
#endif
}

AlcMaterialInstance::AlcMaterialInstance(AlcUUID parentMaterial)
{
    assert(parentMaterial.ValidUUID());

    m_ParentMaterial = parentMaterial;
    m_Type = AlcResourceType::MaterialInstance;
}

AlcMaterialInstance::~AlcMaterialInstance()
{
}

void AlcMaterialInstance::BindResources(AlcCommandBuffer* commandList, AlcVertexType vertexType)
{
#ifdef _WIN32
    PIXBeginEvent(PIX_COLOR_DEFAULT, L"AlcMaterialInstance::BindResources");
#endif
    AlcMaterial* parentMaterial = (AlcMaterial*)AlcResourceManager::GetResource(m_ParentMaterial);
    assert(parentMaterial);
    assert(parentMaterial->GetNumParameters() <= m_ParameterValues.size());
    
    std::vector<ParamDesc>& parameters = parentMaterial->GetParameters();

    // Bind parameter textures/data
    uint32_t bindingIndex = parentMaterial->GetStartBindingIndex(vertexType);
    for (uint32_t i = 0; i < parameters.size(); i++)
    {
        ParamDesc& param = parameters[i];
        ParamValue& value = m_ParameterValues[i];
        if (param.type == ParamType::Texture)
        {
            AlcTexture2D* texture = static_cast<AlcTexture2D*>(AlcResourceManager::GetResource(value.textureId));
            assert(texture);

            commandList->BindTexture(bindingIndex, texture->GetTextureView());
        }
        else if (param.type == ParamType::Buffer)
        {
            ParamData& data = value.dataPtr;

            commandList->BindDynamicBuffer(bindingIndex, data.size, data.ptr);
        }

        bindingIndex++;
    }
#ifdef _WIN32
    PIXEndEvent();
#endif
}

void AlcMaterialInstance::AddTexture(AlcUUID texture)
{
    ParamValue value = {};
    value.textureId = texture;
    m_ParameterValues.push_back(value);
}

void AlcMaterialInstance::AddData(void* data, size_t size)
{
    ParamValue value = {};
    value.dataPtr = { data, size };
    m_ParameterValues.push_back(value);
}
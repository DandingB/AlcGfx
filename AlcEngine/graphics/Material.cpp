#include "Material.h"

const AlcBindingLayout vertexBindingLayout = 
{
    { AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Vertex, 0 }, // MVP matricies
};


AlcMaterial::AlcMaterial(AlcShader* pixelShader, std::vector<AlcUUID> constantTextures, std::vector<ParamDesc> parameters, AlcGraphicsDevice* device)
{
    m_ConstantTextureReferences = constantTextures;
    m_Parameters = parameters;

    AlcBindingLayout bindings = vertexBindingLayout;

    // Pixel shader registers only
    uint32_t textureRegisterCount = 0;
    uint32_t bufferRegisterCount = 0;

    for (int i = 0; i < m_ConstantTextureReferences.size(); i++)
    {
        bindings.push_back({ AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, textureRegisterCount++ });
    }

    for (uint32_t i = 0; i < m_Parameters.size(); i++)
    {
        if (m_Parameters[i].type == ParamType::Texture)
            bindings.push_back({ AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, textureRegisterCount++ });
        else if (m_Parameters[i].type == ParamType::Buffer)
            bindings.push_back({ AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Pixel, bufferRegisterCount++ });
    }

    /*struct AlcRenderTargetDesc
    {
        AlcPixelFormat format;
        bool           blendEnable;
        AlcBlend       srcBlend;
        AlcBlend       destBlend;
        AlcBlendOp     blendOp;
        AlcBlend       srcBlendAlpha;
        AlcBlend       destBlendAlpha;
        AlcBlendOp     blendOpAlpha;
    };*/


    AlcRenderTargets renderTargets =
    {
        { AlcPixelFormat::R8G8B8A8_UNORM, true, AlcBlend::One, AlcBlend::One, AlcBlendOp::Add, AlcBlend::One, AlcBlend::Zero, AlcBlendOp::Add },
        { AlcPixelFormat::R16G16B16A16_Float, false },
        { AlcPixelFormat::R32G32B32A32_Float, false },
    };

    {
        AlcShader vs1("_BUILD/shaderVS.shaderbin");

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
        pipelineDesc.depthStencil = true;
        pipelineDesc.vertexShader = &vs1;
        pipelineDesc.pixelShader = pixelShader;

        m_StaticPipelineState = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
    }
    {
        AlcShader vs1("_BUILD/shader_skinnedVS.shaderbin");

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
        pipelineDesc.depthStencil = true;
        pipelineDesc.vertexShader = &vs1;
        pipelineDesc.pixelShader = pixelShader;

        m_SkinnedPipelineState = std::unique_ptr<AlcPipelineState>(device->CreateGraphicsPipelineState(pipelineDesc));
    }
}

AlcMaterial::~AlcMaterial()
{
}

void AlcMaterial::BindMaterial(AlcCommandBuffer* commandList, AlcVertexType vertexType)
{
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
        AlcTexture* texture = (AlcTexture*)AlcResourceManager::GetResource(textureId);
        commandList->BindTexture(bindingIndex, texture);

        bindingIndex++;
    }
}

AlcMaterialInstance::AlcMaterialInstance(AlcUUID parentMaterial)
{
    m_ParentMaterial = parentMaterial;
}

AlcMaterialInstance::~AlcMaterialInstance()
{
}

void AlcMaterialInstance::BindResources(AlcCommandBuffer* commandList)
{
    AlcMaterial* parentMaterial = (AlcMaterial*)AlcResourceManager::GetResource(m_ParentMaterial);
    assert(parentMaterial);
    assert(parentMaterial->GetNumParameters() <= m_ParameterValues.size());
    
    std::vector<ParamDesc>& parameters = parentMaterial->GetParameters();

    // Bind parameter textures/data
    uint32_t bindingIndex = parentMaterial->GetStartBindingIndex();
    for (uint32_t i = 0; i < parameters.size(); i++)
    {
        ParamDesc& param = parameters[i];
        ParamValue& value = m_ParameterValues[i];
        if (param.type == ParamType::Texture)
        {
            AlcTexture* texture = (AlcTexture*)AlcResourceManager::GetResource(value.textureId);

            commandList->BindTexture(bindingIndex, texture);
        }
        else if (param.type == ParamType::Buffer)
        {
            ParamData& data = value.dataPtr;

            commandList->BindDynamicBuffer(bindingIndex, data.size, data.ptr);
        }

        bindingIndex++;
    }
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
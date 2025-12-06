#include "Material.h"

AlcMaterial::AlcMaterial(AlcShader* pixelShader, AlcGraphicsDevice* device)
{
    AlcRenderTargets renderTargets =
    {
        AlcPixelFormat::R8G8B8A8_UNORM,
        AlcPixelFormat::R16G16B16A16_Float,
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
        pipelineDesc.bindingLayout =
        {
            { AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Vertex, 0 }, // MVP matricies
            { AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 0 }, // Texture 0
        };
        pipelineDesc.renderTargetFormats = renderTargets;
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
        pipelineDesc.bindingLayout =
        {
            { AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Vertex, 0 }, // MVP matricies
            { AlcBindingType::Buffer, AlcShaderAccess::Read, AlcShaderStage::Vertex, 1 }, // Bone matricies
            { AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 0 }, // Texture 0
            { AlcBindingType::Texture, AlcShaderAccess::Read, AlcShaderStage::Pixel, 1 }, // Texture 1
        };
        pipelineDesc.renderTargetFormats = renderTargets;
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

}

AlcMaterialInstance::AlcMaterialInstance(AlcUUID parentMaterial)
{
    m_ParentMaterial = parentMaterial;
}

AlcMaterialInstance::~AlcMaterialInstance()
{
}

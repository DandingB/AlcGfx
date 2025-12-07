#pragma once
#include "resources/ResourceManager.h"
#include "graphics/GfxApiBase.h"
#include "graphics/Mesh.h"

enum class ParamType
{
	Texture,
	Buffer,
};

struct ParamDesc
{
	std::string name;
	ParamType type;
};

class AlcMaterial : public AlcResource
{
public:
	AlcMaterial(AlcShader* pixelShader, AlcGraphicsDevice* device);
	~AlcMaterial();

	void BindMaterial(AlcCommandBuffer* commandList, AlcVertexType vertexType);

private:
	std::vector<AlcUUID> m_ConstantTextureReferences;
	std::vector<ParamDesc> m_Parameters;

	std::unique_ptr<AlcPipelineState> m_StaticPipelineState;
	std::unique_ptr<AlcPipelineState> m_SkinnedPipelineState;
};

class AlcMaterialInstance : public AlcResource
{
public:
	AlcMaterialInstance(AlcUUID parentMaterial);
	~AlcMaterialInstance();

private:
	AlcUUID m_ParentMaterial;
};
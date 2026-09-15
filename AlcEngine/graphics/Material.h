#pragma once
#include "resources/ResourceManager.h"
#include "graphics/GfxApiBase.h"
#include "graphics/Mesh.h"
#include "graphics/Texture2D.h"

#include <variant>

enum class ParamType
{
	Texture, // ParamData is a AlcUUID to a texture
	Buffer,	 // ParamData is data
};

struct ParamDesc
{
	std::string name;
	ParamType type;
};

struct ParamData
{
	void*  ptr;
	size_t size;
};

union ParamValue
{
	AlcUUID textureId;
	ParamData dataPtr;
};


struct AlcMaterialDesc
{
	std::vector<AlcUUID>	constantTextures;
	std::vector<ParamDesc>	parameters;
	AlcShader*				pixelShader;

	bool					twoSided;
};

class AlcMaterial : public AlcResource
{
public:
	AlcMaterial(const AlcMaterialDesc& desc, AlcGraphicsDevice* device);
	~AlcMaterial();

	void BindMaterial(AlcCommandBuffer* commandList, AlcVertexType vertexType);

	inline std::vector<ParamDesc>& GetParameters() { return m_Parameters; }
	inline uint32_t GetStartBindingIndex(AlcVertexType vertexType) { return (vertexType == AlcVertexType::Mesh_Skinned ? 2 : 1) + m_ConstantTextureReferences.size(); }
	inline uint32_t GetNumParameters() { return m_Parameters.size(); }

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

	AlcUUID GetParentMaterial() { return m_ParentMaterial; }

	void BindResources(AlcCommandBuffer* commandList, AlcVertexType vertexType);

	void AddTexture(AlcUUID texture);
	void AddData(void* data, size_t size);

private:
	AlcUUID m_ParentMaterial;
	std::vector<ParamValue> m_ParameterValues;
};
#pragma once
#include "UUID.h"

#include <unordered_map>
#include <string>
#include <atomic>

enum class AlcResourceType
{
	None,
	Mesh,
	MeshSkinned,
	Texture2D,
	Material,
	MaterialInstance,
	Animation,
};

static std::string ResourceTypeToString(AlcResourceType type)
{
	switch (type)
	{
	case AlcResourceType::None: return "None";
	case AlcResourceType::Mesh: return "Mesh";
	case AlcResourceType::MeshSkinned: return "MeshSkinned";
	case AlcResourceType::Texture2D: return "Texture2D";
	case AlcResourceType::Material: return "Material";
	case AlcResourceType::MaterialInstance: return "MaterialInstance";
	case AlcResourceType::Animation: return "Animation";
	default: return "None";
	}
}

class AlcResource
{
public:
	AlcResourceType   m_Type = AlcResourceType::None;
	std::atomic_bool  m_Available;
	std::string		  m_Filename;

public:
	virtual ~AlcResource() = default;
};

class AlcResourceManager
{
	static std::unordered_map<AlcUUID, AlcResource*> m_ResourceMap;

public:
	static AlcResource* GetResource(AlcUUID);
	static AlcResource* GetResourceWithType(AlcUUID resource, AlcResourceType type);
	static bool ResourceExists(AlcUUID);

	static void AddResource(AlcUUID uuid, AlcResource* rc);
	static void Clean();

	static std::unordered_map<AlcUUID, AlcResource*>& GetMap() { return m_ResourceMap; }
};
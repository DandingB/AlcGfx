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
	Texture,
	Material,
	MaterialInstance,
	Animation,
};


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
};
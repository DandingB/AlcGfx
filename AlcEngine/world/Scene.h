#pragma once
#include <vector>
#include <unordered_map>
#include <memory>

#include "math/math.h"
#include "resources/UUID.h"
#include "graphics/GfxApiBase.h"
#include "animation/Skeleton.h"
#include "graphics/Mesh.h"
#include "graphics/Material.h"

using EntityId = uint32_t;
static const EntityId InvalidEntityId = 0;



class Transform
{
public:
	alc::vec3& GetPosition() { return m_Position; }
	alc::quat& GetRotation() { return m_Rotation; }
	alc::vec3& GetScale()	 { return m_Scale; }
	void Invalidate()	     { m_IsDirty = true; }

	alc::mat4 GetWorldMatrix()
	{
		if (m_IsDirty)
		{
			alc::mat4 translationMatrix = alc::translate(GetPosition());
			alc::mat4 rotationMatrix = alc::to_mat4(GetRotation());
			alc::mat4 scaleMatrix = alc::scale(GetScale());
			m_WorldMatrix = translationMatrix * rotationMatrix * scaleMatrix;
			m_IsDirty = false;
		}
		return m_WorldMatrix;
	}

	alc::AABB GetTransformedAABB(const alc::AABB& aabb);

private:
	alc::vec3 m_Position = { 0,0,0 };
	alc::quat m_Rotation = alc::quat::identity();
	alc::vec3 m_Scale    = { 1,1,1 };

	alc::mat4 m_WorldMatrix = alc::mat4::identity();

	bool m_IsDirty = true;
};


class Entity
{
public:
	enum class Type
	{
		Mesh, SkinnedMesh, Light, Camera, None
	};

	Entity() : parent(-1), type(Type::None) {}
	virtual ~Entity() = default;

	Type		GetType()	   { return type; }
	Transform&  GetTransform() { return transform; }
	alc::AABB&  GetLocalAABB() { return localBounds; }

protected:
    std::vector<EntityId> children;
	EntityId  parent;
	Type	  type;
	Transform transform;
	alc::AABB localBounds;
};




class MeshEntity : public Entity
{
public:
	MeshEntity(AlcUUID mesh);

	AlcUUID  GetMeshUUID() { return m_MeshId; }

	void     SetMaterialInstance(uint8_t slot, AlcUUID matinstance) { m_MaterialInstances[slot] = matinstance; }
	AlcUUID  GetMaterialInstance(uint8_t slot)					   { return m_MaterialInstances.at(slot); }

	void	 SetDetailLevel(uint32_t level) { m_DetailLevel = level; }
	uint32_t GetDetailLevel()				{ return m_DetailLevel; }
	
private:
	AlcUUID m_MeshId;
	std::unordered_map<uint8_t, AlcUUID> m_MaterialInstances;

	uint32_t m_DetailLevel = 0;
};


class SkinnedMeshEntity : public MeshEntity
{
public:
	SkinnedMeshEntity(AlcUUID mesh);

	AlcSkeletonPose&		 GetPose()				   { return m_Pose; }
	std::vector<alc::mat4>&	 GetGlobalBoneTransforms() { return m_GlobalBoneTransforms; }

private:
	/* Local bone transforms */
	AlcSkeletonPose m_Pose;

	/* Global bone transforms. These will be sent to the GPU */
	std::vector<alc::mat4> m_GlobalBoneTransforms;

	/* Use other skinnedmesh pose. If not null, m_Pose and m_GlobalBonetransform are ignored. */
	SkinnedMeshEntity* m_pParent;

};



class World
{
public:

	World() : nextId(1) { }

	template <typename T, typename... Args>
	T* CreateEntity(Args&&... args)
	{
		EntityId id = nextId++;
		if (id == InvalidEntityId) id = nextId++;

		std::unique_ptr<T> object = std::make_unique<T>(std::forward<Args>(args)...);

		T* ref = object.get();
		entities[id] = std::move(object);
		return ref;
	}

	void DestroyEntity(EntityId entity);
	void ClearAndSort();
	void Render(const alc::Frustum& frustum, const alc::mat4& viewProj, uint32_t detailLevel, AlcCommandBuffer* cmdBuffer);

	int GetDrawCount() { return drawCount; }
	void ResetDrawCount() { drawCount = 0; }

public:


	EntityId nextId;
	std::unordered_map<EntityId, std::unique_ptr<Entity>> entities;



	typedef std::vector<alc::mat4> GlobalBoneTransforms;

	struct RenderItem
	{
		AlcVertexType vertexType;
		AlcUUID materialId;
		AlcUUID materialInstanceId;

		alc::mat4 world;
		AlcMeshSubset* mesh;
		GlobalBoneTransforms* boneData;
		alc::AABB boundingBox;

		uint32_t detailLevel;
	};

	std::vector<RenderItem> renderItems;

	int drawCount = 0;
};




//class Entity;
//class CameraComponent;
//
//class AlcScene
//{
//public:
//	std::vector<Entity*> m_Entities;
//	CameraComponent* m_pActiveCamera;
//
//public:
//	AlcScene();
//	~AlcScene();
//
//	void AddEntity(Entity* entity);
//	void SetActiveCamera(CameraComponent* camera);
//
//};
//
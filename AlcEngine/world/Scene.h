#pragma once
#include <vector>
#include <unordered_map>
#include <memory>

#include "math/math.h"


using EntityId = uint32_t;


struct Transform
{
	alc::vec3 position;
	alc::quat rotation;
	alc::vec3 scale;
};


class Entity
{
    std::vector<EntityId> children;
	EntityId parent;

	Transform transform;

	alc::AABB localBounds;
};


class World
{
public:
	EntityId CreateEntity();
	void DestroyEntity(EntityId entity);

private:
	std::unordered_map<EntityId, std::unique_ptr<Entity>> entities;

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
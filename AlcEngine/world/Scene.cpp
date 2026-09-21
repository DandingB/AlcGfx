#include "Scene.h"


#ifdef _WIN32
#include <Windows.h>
#include <pix3.h>
#endif

alc::AABB Transform::GetTransformedAABB(const alc::AABB& aabb)
{
	const alc::mat4 world = GetWorldMatrix();
	const alc::vec4 t = world * alc::vec4(aabb.center, 1.0f);

	// Transform the center.
	const alc::vec3 newCenter = alc::vec3(t.x, t.y, t.z);

	// Rotation + scale part of the transform.
	const alc::mat3 linear = alc::mat4::to_mat3(world);

	// Absolute values are required because we're computing
	// the axis-aligned bounds of the transformed box.
	const alc::vec3 newExtents = alc::abs(linear) * aabb.extents;

	return alc::AABB(newCenter, newExtents);
}

MeshEntity::MeshEntity(AlcUUID mesh) : m_MeshId(mesh), Entity()
{

	localBounds = alc::AABB(
		alc::vec3(0, 0, 0),
		alc::vec3(0.1, 0.1, 0.1)
	);

	type = Type::Mesh;
}

SkinnedMeshEntity::SkinnedMeshEntity(AlcUUID mesh) : MeshEntity(mesh)
{
	type = Type::SkinnedMesh;
	m_pParent = nullptr;
}

void World::DestroyEntity(EntityId entity)
{

}

void World::ClearAndSort()
{
#ifdef _WIN32
	PIXBeginEvent(PIX_COLOR_DEFAULT, L"World::ClearAndSort");
#endif

	renderItems.clear();

	for (auto& it : entities)
	{
		Entity* entity = it.second.get();
		if (!entity) continue;

		if (entity->GetType() == Entity::Type::Mesh ||
			entity->GetType() == Entity::Type::SkinnedMesh)
		{
			MeshEntity* meshEntity = static_cast<MeshEntity*>(entity);
			AlcMesh* mesh = (AlcMesh*)AlcResourceManager::GetResource(meshEntity->GetMeshUUID());

			Transform& transform = entity->GetTransform();

			for (uint32_t i = 0; i < mesh->GetSubsets().size(); i++)
			{
				AlcMeshSubset& subset = mesh->GetSubsets().at(i);

				const AlcUUID& materialInstanceID = meshEntity->GetMaterialInstance(i);
				AlcMaterialInstance* materialInstance = (AlcMaterialInstance*)AlcResourceManager::GetResource(materialInstanceID);

				const AlcUUID& materialId = materialInstance->GetParentMaterial();

				RenderItem item;
				item.vertexType = mesh->GetVertexType();
				item.materialId = materialId;
				item.materialInstanceId = materialInstanceID;
				item.world = transform.GetWorldMatrix();
				item.boundingBox = transform.GetTransformedAABB(subset.GetBoundingBox());
				item.detailLevel = meshEntity->GetDetailLevel();
				
				item.mesh = &subset;
				item.boneData = nullptr;

				if (entity->GetType() == Entity::Type::SkinnedMesh)
				{
					SkinnedMeshEntity* skinnedMeshEntity = static_cast<SkinnedMeshEntity*>(meshEntity);
					item.boneData = &skinnedMeshEntity->GetGlobalBoneTransforms();
				}

				renderItems.push_back(item);
			}
		}
	}

	std::sort(renderItems.begin(), renderItems.end(),
		[](const RenderItem& a, const RenderItem& b)
		{
			if (a.vertexType != b.vertexType)
				return a.vertexType < b.vertexType;

			if (a.materialId != b.materialId)
				return a.materialId < b.materialId;

			return a.materialInstanceId < b.materialInstanceId;
		});

#ifdef _WIN32
	PIXEndEvent();
#endif

}

void World::Render(const alc::Frustum& frustum, const alc::mat4& viewProj, uint32_t detailLevel, AlcCommandBuffer* cmdBuffer)
{
#ifdef _WIN32
	PIXBeginEvent(PIX_COLOR_DEFAULT, L"World::Render");
#endif

	AlcVertexType lastVertexType = {};
	AlcUUID lastMaterial = {};
	AlcUUID lastMaterialInstance = {};
	AlcMeshSubset* lastMeshsubset = nullptr;

	//if (detailLevel < 2)
	//	return;

	bool first = true;

	for (const RenderItem& item : renderItems)
	{
		if (item.detailLevel > detailLevel)
			continue; 

		if (!frustum.Intersects(item.boundingBox))
			continue;

		if (first || item.vertexType != lastVertexType)
		{
			lastVertexType = item.vertexType;
			lastMaterial = {};
			lastMaterialInstance = {};
		}

		if (first || item.materialId != lastMaterial)
		{
			AlcMaterial* material = (AlcMaterial*)AlcResourceManager::GetResource(item.materialId);
			material->BindMaterial(cmdBuffer, lastVertexType);
			lastMaterial = item.materialId;
			lastMaterialInstance = {};
		}

		if (first || item.materialInstanceId != lastMaterialInstance)
		{
			AlcMaterialInstance* materialInstance = (AlcMaterialInstance*)AlcResourceManager::GetResource(item.materialInstanceId);
			materialInstance->BindResources(cmdBuffer, lastVertexType);
			lastMaterialInstance = item.materialInstanceId;
		}

		{
			struct TransformationData {
				alc::mat4 modelMatrix;
				alc::mat4 viewProjMatrix;
			} transformationData = { item.world, viewProj };

			cmdBuffer->BindDynamicBuffer(0, sizeof(transformationData), &transformationData);

			if (item.boneData)
			{
				cmdBuffer->BindDynamicBuffer(1, item.boneData->size() * sizeof(alc::mat4), item.boneData->data());
			}

			if (item.mesh != lastMeshsubset)
			{
				cmdBuffer->BindVertexBuffer(item.mesh->GetVertexBuffer());
				cmdBuffer->BindIndexBuffer(item.mesh->GetIndexBuffer());
				lastMeshsubset = item.mesh;
			}
			cmdBuffer->DrawIndexed(item.mesh->GetNumIndicies());
			drawCount++;
		}

		first = false;
	}






	//for (auto& typeIt : sort)
	//{
	//	const AlcVertexType& vertexType = typeIt.first;

	//	for (auto& matIt : typeIt.second)
	//	{
	//		const AlcUUID& materialId = matIt.first;

	//		AlcMaterial* material = (AlcMaterial*)AlcResourceManager::GetResource(materialId);
	//		material->BindMaterial(cmdBuffer, vertexType);

	//		for (auto& instIt : matIt.second)
	//		{
	//			const AlcUUID& matInstancelId = instIt.first;
	//			const std::vector<RenderItem>& items = instIt.second;

	//			AlcMaterialInstance* materialInstance = (AlcMaterialInstance*)AlcResourceManager::GetResource(matInstancelId);
	//			materialInstance->BindResources(cmdBuffer, vertexType);

	//			for (const RenderItem& item : items)
	//			{
	//				struct TransformationData {
	//					alc::mat4 modelMatrix;
	//					alc::mat4 viewMatrix;
	//					alc::mat4 perspectiveMatrix;
	//				} transformationData = { item.world, view, proj };

	//				cmdBuffer->BindDynamicBuffer(0, sizeof(transformationData), &transformationData);

	//				if (item.boneData)
	//				{
	//					cmdBuffer->BindDynamicBuffer(1, item.boneData->size() * sizeof(alc::mat4), item.boneData->data());
	//				}

	//				cmdBuffer->BindVertexBuffer(item.mesh->GetVertexBuffer());
	//				cmdBuffer->BindIndexBuffer(item.mesh->GetIndexBuffer());
	//				cmdBuffer->DrawIndexed(item.mesh->GetNumIndicies());
	//			}
	//		}
	//	}
	//}





	//for (auto& it : entities)
	//{
	//	Entity* entity = it.second.get();
	//	if (!entity) continue;

	//	Transform& transform = entity->GetTransform();

	//	alc::mat4 translationMatrix = alc::translate(transform.GetPosition());
	//	alc::mat4 rotationMatrix	= alc::to_mat4(transform.GetRotation());
	//	alc::mat4 scaleMatrix		= alc::scale(transform.GetScale());
	//	alc::mat4 modelMatrix		= translationMatrix * rotationMatrix * scaleMatrix;

	//	if (entity->GetType() == Entity::Type::Mesh || 
	//		entity->GetType() == Entity::Type::SkinnedMesh)
	//	{
	//		MeshEntity* meshEntity = static_cast<MeshEntity*>(entity);
	//		AlcMesh* mesh = (AlcMesh*)AlcResourceManager::GetResource(meshEntity->GetMeshUUID());

	//		//AlcMaterialInstance* materialInstance1 = (AlcMaterialInstance*)AlcResourceManager::GetResource(meshEntity->GetMaterialInstance(0));
	//		//AlcMaterial* material1 = (AlcMaterial*)AlcResourceManager::GetResource(materialInstance1->GetParentMaterial());
	//		//material1->BindMaterial(cmdBuffer, mesh->GetVertexType());

	//		if (entity->GetType() == Entity::Type::Mesh)
	//		{
	//			struct TransformationData {
	//				alc::mat4 modelMatrix;
	//				alc::mat4 viewMatrix;
	//				alc::mat4 perspectiveMatrix;
	//			} transformationData = { modelMatrix, view, proj };

	//			cmdBuffer->BindDynamicBuffer(0, sizeof(transformationData), &transformationData);
	//		}
	//		else if (entity->GetType() == Entity::Type::SkinnedMesh)
	//		{
	//			SkinnedMeshEntity* skinnedMeshEntity = static_cast<SkinnedMeshEntity*>(meshEntity);
	//			AlcMeshSkinned* skinnedMesh = static_cast<AlcMeshSkinned*>(mesh);

	//			struct TransformationData {
	//				alc::mat4 modelMatrix;
	//				alc::mat4 viewMatrix;
	//				alc::mat4 perspectiveMatrix;
	//			} transformationData = { modelMatrix, view, proj };

	//			struct BoneData {
	//				alc::mat4 bones[128];
	//			} boneData;

	//			memcpy(
	//				boneData.bones,
	//				skinnedMeshEntity->GetGlobalBoneTransforms().data(),
	//				skinnedMeshEntity->GetGlobalBoneTransforms().size() * sizeof(alc::mat4)
	//			);

	//			cmdBuffer->BindDynamicBuffer(0, sizeof(transformationData), &transformationData);
	//			cmdBuffer->BindDynamicBuffer(1, sizeof(boneData), &boneData);
	//		}


	//		AlcUUID currentMaterial = AlcUUID(0);

	//		// Render subsets
	//		for (uint32_t i = 0; i < mesh->GetSubsets().size(); i++)
	//		{
	//			AlcMeshSubset& subset = mesh->GetSubsets().at(i);

	//			AlcMaterialInstance* materialInstance = (AlcMaterialInstance*)AlcResourceManager::GetResource(meshEntity->GetMaterialInstance(i));
	//			

	//			if (currentMaterial != materialInstance->GetParentMaterial())
	//			{
	//				AlcMaterial* material = (AlcMaterial*)AlcResourceManager::GetResource(materialInstance->GetParentMaterial());
	//				material->BindMaterial(cmdBuffer, mesh->GetVertexType());
	//				currentMaterial = materialInstance->GetParentMaterial();
	//			}

	//			materialInstance->BindResources(cmdBuffer, mesh->GetVertexType());
	//			
	//			cmdBuffer->BindVertexBuffer(subset.GetVertexBuffer());
	//			cmdBuffer->BindIndexBuffer(subset.GetIndexBuffer());
	//			cmdBuffer->DrawIndexed(subset.GetNumIndicies());
	//		}
	//	}
	//}

#ifdef _WIN32
	PIXEndEvent();
#endif
}
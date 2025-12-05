#include "ResourceManager.h"

std::unordered_map<AlcUUID, AlcResource*> AlcResourceManager::m_ResourceMap;

AlcResource* AlcResourceManager::GetResource(AlcUUID resource)
{
    auto item = m_ResourceMap.find(resource);
    if (item != m_ResourceMap.end())
    {
        return item->second;
    }
    //OutputDebugString(L"ERROR: AlcUUID not in ResourceMap!\n");
    return nullptr;
}

AlcResource* AlcResourceManager::GetResourceWithType(AlcUUID resource, AlcResourceType type)
{
    auto item = m_ResourceMap.find(resource);
    if (item != m_ResourceMap.end())
    {
        if (item->second->m_Type == type)
            return item->second;
        else
        {
            //OutputDebugString(L"ERROR: Resource not corrent type!\n");
            return nullptr;
        }
    }
    //OutputDebugString(L"ERROR: AlcUUID not in ResourceMap!\n");
    return nullptr;
}

bool AlcResourceManager::ResourceExists(AlcUUID resource)
{
    return m_ResourceMap.find(resource) != m_ResourceMap.end();
}

void AlcResourceManager::AddResource(AlcUUID uuid, AlcResource* rc)
{
    m_ResourceMap.insert({ uuid, rc });
}

void AlcResourceManager::Clean()
{
    for (auto& item : m_ResourceMap)
    {
        if (item.second)
        {
            delete item.second;
        }
    }
}

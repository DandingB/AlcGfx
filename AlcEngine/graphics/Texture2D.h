#pragma once
#include "graphics/GfxApiBase.h"
#include "resources/ResourceManager.h"
#include <memory>

class AlcTexture2D : public AlcResource
{
public:
	AlcTexture2D(AlcTexture* texture) { m_Texture = std::unique_ptr<AlcTexture>(texture); }

	AlcTexture* GetTexture() { return m_Texture.get(); }

private:
	std::unique_ptr<AlcTexture> m_Texture;
};
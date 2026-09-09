#pragma once
#include "graphics/GfxApiBase.h"
#include "resources/ResourceManager.h"
#include <memory>

class AlcTexture2D : public AlcResource
{
public:
	AlcTexture2D(AlcTexture* texture, AlcTextureView* view) 
	{ 
		m_Texture = std::unique_ptr<AlcTexture>(texture); 
		m_View = std::unique_ptr<AlcTextureView>(view);
		m_Type = AlcResourceType::Texture2D;
	}

	AlcTexture* GetTexture() { return m_Texture.get(); }
	AlcTextureView* GetTextureView() { return m_View.get(); }

private:
	std::unique_ptr<AlcTexture> m_Texture;
	std::unique_ptr<AlcTextureView> m_View;
};
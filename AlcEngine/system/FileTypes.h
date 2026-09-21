#pragma once
#include "resources/UUID.h"
#include "graphics/GfxApiBase.h"

#pragma pack(push, 1)

enum class AlcFileType
{
	MESH = 0,
	SKINNED_MESH = 1,
	ANIMATION = 2,
	TEXTURE = 3,
	MATERIAL = 4,
	MATERIALINST = 5,
};

enum class AlcTextureFormat : uint16_t
{
	Unknown = 0,
	R8G8B8A8_UNORM = 1,
	R8G8B8A8_UNORM_SRGB = 2,
	R32G32B32A32_Float = 3,
	R16G16B16A16_Float = 4,

	BC1_UNORM = 6,
	BC2_UNORM = 7,
	BC3_UNORM = 8,
	BC1_UNORM_SRGB = 9,
	BC2_UNORM_SRGB = 10,
	BC3_UNORM_SRGB = 11,
};

struct AlcFileHeader
{
	uint32_t	magic = 0x31434C41;
	AlcUUID		uuid;
	AlcFileType type;
};

struct AlcFileMeshHeader
{
	uint32_t m_SubsetCount;
};

struct AlcFileMeshSubsetHeader
{
	uint32_t m_VertexCount;
	uint32_t m_IndexCount;
};


struct AlcFileTextureHeader
{
	uint32_t width;
	uint32_t height;
	uint32_t depth;
	uint8_t  arraysize;
	uint8_t  mipcount;
	uint16_t format;
	uint64_t sizeinbytes;
};

struct AlcFileAnimation_Header
{
	float duration;
	float rate;
	uint32_t numChannels;
}; 

struct AlcFileAnimationChannel_Header
{
	std::string name;
	uint32_t numPositionKeys;
	uint32_t numRotationKeys;
	uint32_t numScalingKeys;
};


struct AlcFileAnimKey
{
	float time;
	float x, y, z, w;
};

struct AlcFileMaterial_Header
{
	char	 pixelShader[64];
	uint16_t numConstantTextures;
	uint16_t numParameters;
};

struct AlcFileMaterialParam_Header
{
	uint16_t	parameterType;
};

struct AlcFileMaterialInstance_Header
{
	AlcUUID  parentMaterial;
	uint16_t numParameters;
};

struct AlcFileMaterialInstanceParam_Header
{
	uint16_t	parameterType;
};

#pragma pack(pop)


struct AlcArchive_Header
{
	char      Format[4];
	uint16_t  nTOCEntries;
};

struct AlcArchive_TOCItem
{
	uint32_t	StringSize;
	std::string FileName;
	AlcUUID		UUID;
	uint64_t	Offset;
	uint64_t	FileSize;
};

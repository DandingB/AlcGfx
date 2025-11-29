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

//struct AlcFileTextureHeader
//{
//	uint32_t width;
//	uint32_t height;
//	uint16_t bit_count;
//	uint16_t reserved1;
//	ALC_FORMAT format;
//};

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

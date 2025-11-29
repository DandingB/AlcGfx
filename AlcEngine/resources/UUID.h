#pragma once
#include <algorithm>
#include <stdlib.h>

class AlcUUID
{
	uint64_t m_UUID;

public:
	AlcUUID();
	AlcUUID(uint64_t uuid);
	AlcUUID(const AlcUUID&) = default;

	operator uint64_t() const { return m_UUID; }

	bool ValidUUID();
};

namespace std
{
	template<>
	struct hash<AlcUUID>
	{
		std::size_t operator()(const AlcUUID& uuid) const
		{
			return hash<uint64_t>()((uint64_t)uuid);
		}
	};
}
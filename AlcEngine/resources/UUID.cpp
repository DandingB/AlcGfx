#include "UUID.h"
#include <random>

static std::random_device s_RandomDevice;
static std::mt19937_64 s_Engine(s_RandomDevice());
static std::uniform_int_distribution<uint64_t> s_UniformDistribution;

AlcUUID::AlcUUID()
{
	m_UUID = s_UniformDistribution(s_Engine);
}

AlcUUID::AlcUUID(uint64_t uuid)
{
	m_UUID = uuid;
}

bool AlcUUID::ValidUUID()
{
	if (m_UUID != 0)
		return true;
	return false;
}

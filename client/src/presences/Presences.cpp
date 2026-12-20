#include "presences/Presences.h"

#include <utility>

// **********
// * PUBLIC *
// **********
void Presences::Clear()
{
	m_presencesMap.clear();
}

const PresenceView* Presences::Find(const std::string& userId) const
{
	const PresencesMap::const_iterator presencesMapIterator = m_presencesMap.find(userId);
	if (presencesMapIterator == m_presencesMap.cend())
	{
		return nullptr;
	}

	return &presencesMapIterator->second;
}

void Presences::Set(PresenceView presence)
{
	// NOTE: The key is a copy of the user id because the presence keeps its own
	m_presencesMap[presence.userId] = std::move(presence);
}

void Presences::Set(std::vector<PresenceView> presences)
{
	for (PresenceView& presence : presences)
	{
		Set(std::move(presence));
	}
}

void Presences::SetAll(std::vector<PresenceView> presences)
{
	Clear();
	Set(std::move(presences));
}

#include "presences/Presences.h"

// **********
// * PUBLIC *
// **********
void Presences::Clear()
{
    m_presencesMap.clear();
}

const PresenceView* Presences::Find(const std::string& userId) const
{
    PresencesMap::const_iterator presencesMapIterator = m_presencesMap.find(userId);
    if (presencesMapIterator == m_presencesMap.cend())
    {
        return nullptr;
    }

    return &presencesMapIterator->second;
}

void Presences::Set(const PresenceView& presence)
{
    m_presencesMap[presence.userId] = presence;
}

void Presences::Set(const std::vector<PresenceView>& presences)
{
    for (const PresenceView& presence : presences)
    {
        Set(presence);
    }
}

void Presences::SetAll(const std::vector<PresenceView>& presences)
{
    Clear();
    Set(presences);
}

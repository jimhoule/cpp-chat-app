#pragma once

#include "views/PresenceView.h"

#include <string>
#include <unordered_map>
#include <vector>

class Presences
{
public:
    void Clear();
    // NOTE: nullptr if no presence yet
    [[nodiscard]] const PresenceView* Find(const std::string& userId) const;
    // NOTE: Adds or overwrites a presence
    void Set(const PresenceView& presence);
    // NOTE: Adds or overwrites these presences keeping every other entry
    void Set(const std::vector<PresenceView>& presences);
    // NOTE: Sets every presence to this list dropping any other entry
    void SetAll(const std::vector<PresenceView>& presences);

private:
    using PresencesMap = std::unordered_map<std::string, PresenceView>;

    PresencesMap m_presencesMap = {};
};

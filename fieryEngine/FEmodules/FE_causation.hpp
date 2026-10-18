#pragma once

#include "FE_core.hpp"
#include "FE_entities.hpp"
// fiery engine module - causation is for triggering geo events
namespace FE {
class Causation {
    bool checkForThreat(missileItem* msl)
    {
        double lat = msl->missileObject.targetPosition.lat;
        double lon = msl->missileObject.targetPosition.lon;
        double radius = msl->payload;
        bool isThreat = FE::core::isWithinBB(motus::Position { lat, lon }, radius);
        if (isThreat) {
            std::vector<structureItem*> strs = FE::core::getAllStructuresAt(msl->missileObject.targetPosition, msl->payload);
            for (auto& it : strs) {
                playerMap.find(it->ownerId)->second->threats.push_back(msl->missileObject.id);
            }
        }
        return isThreat;
    }
    inline structureItem* setClosest(missileItem* msl)
    {
        structureItem* str = FE::core::getStructureAt(msl->missileObject.targetPosition, R * (GEO.angularDistanceTo(GEO.getPosition(msl->missileObject), msl->missileObject.targetPosition)));
        return str;
    }
};
inline Causation causation;
}

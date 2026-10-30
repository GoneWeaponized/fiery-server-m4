#pragma once

#include "FE_core.hpp"
#include "FE_entities.hpp"
#include "entities/FE_missile.hpp"
// fiery engine module - causation is for triggering geo events
namespace FE {
namespace causation {
    inline bool checkForThreat(missileEntity& msl)
    {
        double lat = msl.mslObj->targetPosition.lat;
        double lon = msl.mslObj->targetPosition.lon;
        double rad = missileTypes.find(msl.missileType)->second->blastRaduis;
        bool doesThreaten = FE::core::isWithinBB(motus::Position { lat, lon }, rad);
        if (doesThreaten) {
            msl.threatens = FE::core::getAllStructuresAt(motus::Position { lat, lon }, rad);
        }
        return doesThreaten;
    }
    inline structureItem* setClosest(missileEntity* msl)
    {
        structureItem* str = FE::core::getStructureAt(msl->mslObj->targetPosition, R * (GEO.angularDistanceTo(GEO.getPosition(*(msl->mslObj)), msl->mslObj->targetPosition)));
        return str;
    }
}
}

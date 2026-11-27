#pragma once

#include "../../GeoOp.hpp"
#include "../../lib/FE_util.hpp"
#include "../FE_causation.hpp"
#include "../FE_core.hpp"
#include "../FE_entities.hpp"
#include "../entities/FE_missile.hpp"
/*
 * a structure always has a structureItem data. Since it's always on the map no matter what.
 * that being said, we jsut need structure itself to have its own methods unique to that structure
 * for example, a missileLauncher is not just a structure it is an interface that is carried by everything that can
 * so let's declare the missileLauncher interface that can be inherited by anything that requires it.
 * one struct, not more, not less.
 * Though, how will I make it work?
 * Eh lets just eh eh eh
 * Q: what do we need to launch a missile?
 * A: we need missile by it's ID -> FE_missile.hpp stores missiles in a vector.
 * eh lets just loop through the vector
 * no wait, missile ID corresponds to the Vector's
 * NO WAIT, UNORDERED MAP!
 * Then we need the launcher's position.
 * then the range checks
 * and lastly, we create a new GenericGeoObject and pass it to a FE_entities missileEntity and off it goes!
 * we should NOT forget to store it in a place where it all can be processed by the game loop.
 */

namespace FE {
namespace missileInterface {
    inline bool launchMissile(short mslTypeId, motus::Position launchPos, motus::Position targetPos, std::string owner)
    {
        auto mslIt = missileTypes.find(mslTypeId);
        if (mslIt == missileTypes.end()) {
            return false;
        }
        if ((R * (GEO.angularDistanceTo(launchPos, targetPos)) / 1000) > mslIt->second->range) {
            return false;
        }
        motus::GenericGeoObject* mslObj = new motus::GenericGeoObject;
        mslObj->startPosition = launchPos;
        mslObj->targetPosition = targetPos;
        mslObj->position = launchPos;
        mslObj->angularDistanceCovered = 0.0;
        mslObj->totalAngularDistance = GEO.angularDistanceTo(launchPos, targetPos);
        mslObj->speed = mslIt->second->speed;
        mslObj->bearing = GEO.bearingTo(launchPos, targetPos);
        mslObj->id = generate_random_string(16);
        missileEntity* msl = new missileEntity(mslTypeId, mslObj, owner, false);
        FE::causation::checkForThreat(*msl);
        trueMissileMap.insert({ mslObj->id, msl });
        double* min = new double[2] { mslObj->getPositionThis()->position.lat, mslObj->getPositionThis()->position.lon };
        double* max = new double[2] { mslObj->getPositionThis()->position.lat, mslObj->getPositionThis()->position.lon };
        missilesTree.Insert(min, max, msl);
        delete[] min;
        delete[] max;
        return true;
    }
}
}

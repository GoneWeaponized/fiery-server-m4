#pragma once

#include "../GeoOp.hpp"
#include "FE_entities.hpp"
#include "interfaces/FE_missileLauncher.hpp"

// here we go again
// TODO handle pointer deletion. Update NodeJs or Kotlin client to remove any deleted structure

using Position = motus::Position;
namespace FE {

class missile_site : public structureItem {
    /*
     * What does even the missile site need?
     * It needs missileTypes in it.
     * It's basic structureItem data and waht else?
     * It ain't gonna move so no GenericgeoObject is needed.
     */

public:
    short maxCapacity = 30;
    std::unordered_map<short, short> storedMissiles; // short = missileTypeId(key), short = count(value)
    void onDestroy() override
    {
        delete this;
    }
    void addMissile(short ID, short count)
    {
        if (maxCapacity > 0) {
            storedMissiles[ID] += count;
            maxCapacity -= count;
        }
    }
    bool launchAt(short mslTypeId, Position target)
    {
        if (storedMissiles.at(mslTypeId) > 0) {
            FE::missileInterface::launchMissile(mslTypeId, Position { this->min[0], this->min[1] }, target, this->ownerId);
            storedMissiles.at(mslTypeId)--;
            return true;
        } else {
            return false;
        }
    }
};

class SAM_site : public structureItem {
    /*
     * SO, we are here again at SAM sites. We need SAM site to store what? Interceptor ID and count
     * will add reload times later.
     */
public:
    int engagementDistance;
    int maxDetectionRange;
    std::unordered_map<short, short> storedInterceptors;
    short maxCapacity = 30;

    void addInterceptor(short ID, short count)
    {
        if (maxCapacity > 0) {
            storedInterceptors[ID] += count;
            maxCapacity -= count;
        }
    }
    bool launchAt(short interceptorTypeId, std::string targetID)
    {
        if (storedInterceptors.at(interceptorTypeId) > 0) {

            return true;
        }
        return false;
    }

    void onDestroy() override
    {
        delete this;
    }
};
}
// to access derived class from a base class pointer, cast that base class pointer to derived one.

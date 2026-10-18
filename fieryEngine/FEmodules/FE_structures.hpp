#pragma once

#include "../GeoOp.hpp"
#include "FE_entities.hpp"
// here we go again
using Position = motus::Position;
namespace FE {
class sam_site : public structureItem {
public:
    float detectionRange;
    float maxInterceptionRange;

    std::vector<std::string> threatList;
    std::vector<interceptorItem> interceptors;
    void setTarget(missileItem* msl)
    {
        for (auto& it : interceptors) {
            if (it.range <= R * (GEO.angularDistanceTo(it.position, GEO.getPosition(msl->missileObject)))) {
                it.target = GEO.getInterceptPosition(msl->missileObject, it.interceptorObject);
            }
        }
    }
    void getMaxInterceptRange()
    {
        maxInterceptionRange = this->interceptors.begin()->range;
        for (auto& it : this->interceptors) {
            if (it.range > maxInterceptionRange) {
                maxInterceptionRange = it.range;
            }
        }
    }
    void tick()
    {
    }
};
}
// to access derived class from a base class pointer, cast that base class pointer to derived one.

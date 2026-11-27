#pragma once

#include "../../GeoOp.hpp"
#include "../../lib/FE_util.hpp"
#include "../FE_core.hpp"
#include "../FE_entities.hpp"
#include "../entities/FE_missile.hpp"
#include <string>
/*
 * What we do to launch interceptor?
 * We need to know if the target is in valid range and the SAM site is operational
 * Target Acquisition happens when a missile is threatening us, wait for missile until it reaches
 */

/*
 * Problems:
 * We need to fire only when missile is in valid range
 * when missile reaches another SAM's range it must revaluate or else we'll be fucked.
 * NNSearch next SAM then tell that SAM to observe? But how will the SAM know if the target should be off loaded to next SAM?
 */

namespace FE {
namespace interceptorInterface {
    // inline short findBestInterceptor(missile& target, short ID)
    // {
    //     if (interceptorTypes.at(ID)->speed > target.speed) {
    //         return ID;
    //     } else
    //         return -1;
    // }
    inline void launchInterceptor(motus::GenericGeoObject& target, short interceptorTypeId, motus::Position launchPosition, bool isFollowing = false, std::string owner = "NULL")
    {
        motus::GenericGeoObject* interceptorObj = new motus::GenericGeoObject;
        interceptorObj->angularDistanceCovered = 0.0;
        interceptorObj->id = generate_random_string(16);
        interceptorObj->speed = interceptorTypes.at(interceptorTypeId)->speed;
        interceptorObj->startPosition = launchPosition;
        interceptorObj->position = launchPosition;
        motus::Position interceptionPoint = GEO.getInterceptPosition(target, *interceptorObj);
        interceptorObj->targetPosition = interceptionPoint;
        interceptorObj->bearing = GEO.bearingTo(launchPosition, interceptionPoint);
        interceptorObj->totalAngularDistance = GEO.angularDistanceTo(launchPosition, interceptionPoint);
        interceptorEntity* interceptor = new interceptorEntity(interceptorTypeId, owner, interceptorObj, target.id);
        interceptors.insert({ interceptorObj->id, interceptor });
    }
    inline bool canIntercept(missileEntity& msl, motus::Position SAMLocation, short interceptorTypeId, bool isFollowing, std::string owner)
    {
        int distanceToTarget = R * GEO.angularDistanceTo(msl.mslObj->getPositionThis()->position, SAMLocation);
        if (distanceToTarget > interceptorTypes.at(interceptorTypeId)->range) {
            return false;
        }
        motus::GenericGeoObject* interceptor = new motus::GenericGeoObject;
        interceptor->angularDistanceCovered = 0.0;
        interceptor->id = generate_random_string(16);
        interceptor->speed = interceptorTypes.at(interceptorTypeId)->speed;
        interceptor->startPosition = SAMLocation;
        interceptor->position = SAMLocation;
        if (GEO.getInterceptPosition(*msl.mslObj, *interceptor).lat == SAMLocation.lat && GEO.getInterceptPosition(*msl.mslObj, *interceptor).lon == SAMLocation.lon) {
            delete interceptor;
            return false;
        }
        delete interceptor;
        FE::interceptorInterface::launchInterceptor(*msl.mslObj, interceptorTypeId, SAMLocation, isFollowing, owner);
        return true;
    }
} // interceptorInterface
} // FE

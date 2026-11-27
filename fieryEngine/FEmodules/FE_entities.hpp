#pragma once

#include "../GeoOp.hpp"
#include <vector>

enum structure_type {
    BASE,
    OVERLORD,
    SAM_SITE,
    CIWS,
    ARTILLERY,
    AIRBASE,
    MISSILE_SITE
}; // matches the JS ../../entities/buildables.js

struct player {
    player(std::string ID, motus::Position position)
        : id(std::move(ID))
        , position(std::move(position))
    {
    }
    std::string id;
    motus::Position position;
    std::vector<std::string> threats; // stores ID of threats, should be only owner ID so everything related to that Owner becomes a threat. But we can make indivudal threats as well.
};
class structureItem {
public:
    double min[2]; // lat long
    double max[2]; // lat long
    std::string subId = "NULL";
    std::string ownerId = "NULL";
    float HP = 100;
    structure_type structure;
    virtual void onDestroy() { }
};

// new missile type creation here.
struct missileEntity {

    missileEntity(short missileType, motus::GenericGeoObject* mslObj,
        std::string ownerId, bool isBeingIntercepted)
        : missileType(missileType)
        , mslObj(mslObj)
        , ownerId(std::move(ownerId))
        , isBeingIntercepted(isBeingIntercepted)
    {
    }
    short missileType;
    motus::GenericGeoObject* mslObj;
    bool isBeingIntercepted;
    std::string ownerId;
    std::vector<std::string> inboundInterceptors;
    /*std::string SAMthatWillFireAtMe;*/ // evaluated at runtime, not loaded from js.
    std::vector<std::string>
        threatens; // no need to pass from or save in persistence, can be
                   // evaluated at runtime.
    void tick()
    {
        GEO.objectMove(*(this->mslObj));
    }
    // ~missileEntity() { delete mslObj; }
};
struct interceptorEntity {
    interceptorEntity(short interceptorTypeId, std::string ownerId,
        motus::GenericGeoObject* interceptorObj,
        std::string targetId)
        : interceptorTypeId(interceptorTypeId)
        , ownerId(std::move(ownerId))
        , interceptorObj(interceptorObj)
        , targetId(std::move(targetId))
    {
    }
    short interceptorTypeId;
    std::string ownerId;
    motus::GenericGeoObject* interceptorObj;
    std::string targetId; // will be storing what does it intercept.
    std::vector<std::string> threatens;
    void tick()
    {
        GEO.objectMove(*(this->interceptorObj));
    }
    ~interceptorEntity() { delete interceptorObj; }
};

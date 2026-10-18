#pragma once

#include "../GeoOp.hpp"
#include <vector>

enum structure_type {
    BASE,
    OVERLORD,
    SAM_SITE,
    CIWS,
    ARTILLERY,
    AIRBASE
}; // matches the JS ../../entities/buildables.js
enum warhead_type {
    HIGH_EXPLOSIVE,
    HEAT,
    THERMOBARIC,
    KINETIC,
    INCENDIARY,
    ELECTROMAGNETIC_PULSE,
    NUKE,
    FART
};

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
    double min[2];
    double max[2];
    std::string subId = "NULL";
    std::string ownerId = "NULL";
    float HP = 100;
    structure_type structure;
};
struct missileItem {

    missileItem(std::string owner, warhead_type wh, float payload, float speed,
        motus::GenericGeoObject missileObject)
        : owner(std::move(owner))
        , wh(wh)
        , payload(payload)
        , speed(speed)
        , missileObject(std::move(missileObject))
    {
    }
    std::string owner;
    warhead_type wh;
    float payload;
    float speed;
    motus::GenericGeoObject missileObject;
};
struct interceptorItem {

    interceptorItem(motus::GenericGeoObject interceptorObject, float speed,
        float range, motus::Position position, motus::Position target)
        : interceptorObject(std::move(interceptorObject))
        , speed(speed)
        , range(range)
        , position(position)
        , target(target)
    {
    }
    motus::GenericGeoObject interceptorObject;
    float speed;
    float range;
    motus::Position position;
    motus::Position target;
};

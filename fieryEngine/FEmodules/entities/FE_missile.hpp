#pragma once

#include <unordered_map>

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

struct missile {

    missile(short ID, int range, float payload, warhead_type warhead,
        float blastRaduis, float speed)
        : ID(ID)
        , range(range)
        , payload(payload)
        , warhead(warhead)
        , blastRaduis(blastRaduis)
        , speed(speed)
    {
    }
    short ID;
    int range;
    float payload;
    warhead_type warhead;
    float blastRaduis;
    float speed;
    // we don't even need the struct of genericMissile atp. We can have the
    // missile this thing then have a ID and it's GenericGeoObject there wait a
    // miniute, if GenericGeoObject is moving, we can just call a missile object's
    // onDestinationReach function???
};

struct interceptor {
    interceptor(short ID, int range, warhead_type warhead, float speed)
        : ID(ID)
        , range(range)
        , warhead(warhead)
        , speed(speed)
    {
    }
    short ID;
    int range;
    warhead_type warhead;
    float speed;
};
inline std::unordered_map<short, interceptor*> interceptorTypes;
inline std::unordered_map<short, missile*> missileTypes;

inline void defineMslType(short ID, int range, float payload, int warhead, float blastRaduis, float speed)
{
    missile* missileType = new missile(ID, range, payload, static_cast<warhead_type>(warhead), blastRaduis, speed);
    missileTypes[ID] = missileType;
}
inline void defineInterceptorType(short ID, int range, warhead_type warhead, float speed)
{

    interceptor* interceptorType = new interceptor(ID, range, warhead, speed);
    interceptorTypes.insert({ ID, interceptorType });
}
// when a missile type is created, all launchers should have that type ID in them.
// when a missile is requested to be launched, the missile thing creates a missile object. Since the missile is already defined here, an object that has ID
// and information about it's position along with oh yeah that's a GenericGeoObject
// So we make a GenericGeoObject and assign it's mem address to the missile object and hence, the missile keep flying we

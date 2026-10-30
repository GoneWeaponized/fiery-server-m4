#pragma once

#include "GeoOp.hpp"
#ifndef FE_ENGINE_HPP
#define FE_ENGINE_HPP

#include <string>

namespace FE {
namespace engine {
    void createMissile(short mslType, motus::Position startPos, motus::Position targetPos, double totalAngularDistanceCovered, std::string ID); // adds a already flying missile into map
    // void addMissile(std::string subId, double pos[], double dest[], float speed, short payload, short warhead, float blastRadius, std::string own);
    void removeFromMap(std::string key);
    void moveMissile(std::string key);
    void startEngine();
    void stopEngine();
}
}

#endif

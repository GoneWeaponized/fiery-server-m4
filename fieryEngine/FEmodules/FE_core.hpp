#pragma once

#include "../GeoOp.hpp"
#include "../lib/RTree.h"
#include "./entities/FE_missile.hpp"
#include "FE_entities.hpp"
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

constexpr int MAX_NODES = 16;

inline std::unordered_map<std::string, structureItem*> mapStructures;
inline std::unordered_map<std::string, missileEntity*> trueMissileMap;
inline std::unordered_map<std::string, player*> playerMap;
inline std::unordered_map<std::string, interceptorEntity*> interceptors;
inline RTree<structureItem*, double, 2, double, MAX_NODES> structuresTree;
inline RTree<missileEntity*, double, 2, double, MAX_NODES> missilesTree;

namespace FE {
namespace core {
    auto getRtree();
    float dmgVal(warhead_type wh, float distance, float payloadSize);
    void addMsl(warhead_type warhead, float payloadSize, float mslSpeed, float blastRadius,
        motus::GenericGeoObject mslObj, std::string own);
    void insertStructure(double a, double b, float hp, std::string id,
        std::string own, int type);
    void addPlayer(std::string ID, motus::Position position);
    bool searchAndGo(structureItem* val);
    bool searchAndStop(structureItem* val);
    bool searchAndGetWithinDistance(structureItem* val, motus::Position pos,
        float distance);
    structureItem* getStructureAt(motus::Position pos, double distance);
    missileEntity* isMissileWithinBB(motus::Position pos, double distance);
    std::vector<std::string> getAllStructuresAt(motus::Position pos,
        double distance);
    // SAM candidates owned by ownerId, ordered nearest-first globally. The
    // optional maxDistance is an exact-distance cutoff, not a map-search box.
    std::vector<structureItem*> getNearestSAMs(motus::Position pos,
        const std::string& ownerId, double maxDistance = -1.0);
    // Calls trySAM in nearest-first order and stops as soon as it returns true.
    // This avoids allocating or scanning the rest of an owner's SAM list.
    bool tryNearestSAMs(motus::Position pos, const std::string& ownerId,
        const std::function<bool(structureItem*)>& trySAM);
    // we need a new method that takes the nearest SAM and assigns it to the missile for interception.
    //  then when missile enters a new SAM's range 'while being intercepted by another, we revaluate
    bool isWithinBB(motus::Position pos);
    bool isWithinBB(motus::Position pos, float distance);
    void damageEvent(motus::Position pos, short ID);
    // change this to use the missileItem in determining the dmg
} // namespace core
} // namespace FE

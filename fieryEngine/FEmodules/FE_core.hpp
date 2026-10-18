#pragma once

#include "../GeoOp.hpp"
#include "FE_entities.hpp"
#include <string>
#include <unordered_map>
#include <vector>

inline std::unordered_map<std::string, structureItem*> mapStructures;
inline std::unordered_map<std::string, missileItem*> missileMap;
inline std::unordered_map<std::string, player*> playerMap;

namespace FE {
namespace core {
    float dmgVal(warhead_type wh, float distance, float payloadSize);
    void addMsl(warhead_type warhead, float payloadSize, float mslSpeed,
        motus::GenericGeoObject mslObj, std::string own);
    void insertStructure(double a, double b, float hp,
        std::string id, std::string own, int type);
    void addPlayer(std::string ID, motus::Position position);
    bool searchAndGo(structureItem* val);
    bool searchAndStop(structureItem* val);
    bool searchAndGetWithinDistance(structureItem* val, motus::Position pos,
        float distance);
    structureItem* getStructureAt(motus::Position pos, double distance);
    std::vector<structureItem*> getAllStructuresAt(motus::Position pos, double distance);
    bool isWithinBB(motus::Position pos);
    bool isWithinBB(motus::Position pos, float distance);
    void damageEvent(
        motus::Position pos, float distance, missileItem& msl); // change this to use the missileItem in determining the dmg
} // namespace core
} // namespace FE

#include "FE_core.hpp"
#include "../lib/RTree.h"
#include "FE_entities.hpp"
#include <cmath>
#include <iostream>
#include <unordered_map>

constexpr int MAX_NODES = 16;

RTree<structureItem*, double, 2, double, MAX_NODES> structuresTree;
RTree<player*, double, 2> playerTree;

void FE::core::addMsl(warhead_type warhead, float payloadSize, float mslSpeed,
    motus::GenericGeoObject mslObj, std::string own)
{
    missileItem* missile = new missileItem(own, warhead, payloadSize, mslSpeed, mslObj);
    missileMap.insert({ missile->missileObject.id, missile });
}

void FE::core::insertStructure(double a, double b, float hp,
    std::string id, std::string own, int type)
{
    structureItem* newStr = new structureItem;
    newStr->min[0] = a;
    newStr->max[0] = a;
    newStr->min[1] = b;
    newStr->max[1] = b;
    newStr->HP = hp;
    newStr->ownerId = own;
    newStr->subId = id;
    newStr->structure = structure_type(type);
    structuresTree.Insert(newStr->min, newStr->max, newStr);
    mapStructures.insert({ id, newStr });
}

void FE::core::addPlayer(std::string ID, motus::Position Position)
{
    player* newPlayer = new player(ID, Position);
    playerMap.insert({ ID, newPlayer });
    double* min = new double_t[2] { Position.lat, Position.lat };
    double* max = new double_t[2] { Position.lon, Position.lon };
    playerTree.Insert(min, max, newPlayer);
}

bool FE::core::searchAndGo(structureItem* val) { return true; }

bool FE::core::searchAndStop(structureItem* val) { return false; }

bool FE::core::searchAndGetWithinDistance(structureItem* val,
    motus::Position pos, float distance)
{
    if (motus::GeoOp::distance(pos.lat, pos.lon, val->min[0], val->min[1]) < distance) {
        return true;
    }
    return false;
}
bool FE::core::isWithinBB(motus::Position pos)
{
    structureItem* temp = new structureItem;
    temp->min[0] = pos.lat;
    temp->max[0] = pos.lat;
    temp->min[1] = pos.lon;
    temp->max[1] = pos.lon;
    if (structuresTree.Search(temp->min, temp->max, FE::core::searchAndStop) > 0) {
        delete temp;
        return true;
    }
    return false;
}
bool FE::core::isWithinBB(motus::Position pos, float distance)
{
    double latRadius = (distance / R) * RAD_TO_DEG;
    double cosLat = std::cos(pos.lat / RAD_TO_DEG);
    double lonRadius = latRadius / std::max(std::abs(cosLat), 1e-6);

    double min[2] = {
        pos.lat - latRadius,
        pos.lon - lonRadius
    };

    double max[2] = {
        pos.lat + latRadius,
        pos.lon + lonRadius
    };

    bool found = false;

    structuresTree.Search(
        min, max,
        [&found, pos, distance](structureItem* val) -> bool {
            double actualDistance = motus::GeoOp::distance(
                pos.lat, pos.lon,
                val->min[0], val->min[1]);
            if (actualDistance < distance) {
                found = true;
                return false;
            }

            return true;
        });

    return found;
}

structureItem* FE::core::getStructureAt(motus::Position pos, double distance)
{
    double latRadius = (distance / R) * RAD_TO_DEG;
    double cosLat = std::cos(pos.lat / RAD_TO_DEG);
    double lonRadius = latRadius / std::max(std::abs(cosLat), 1e-6);

    double min[2] = {
        pos.lat - latRadius,
        pos.lon - lonRadius
    };

    double max[2] = {
        pos.lat + latRadius,
        pos.lon + lonRadius
    };

    structureItem* foundStructure;

    structuresTree.Search(
        min, max,
        [&foundStructure, pos, distance](structureItem* val) -> bool {
            double actualDistance = motus::GeoOp::distance(
                pos.lat, pos.lon,
                val->min[0], val->min[1]);
            if (actualDistance < distance) {
                foundStructure = val;
                return false;
            }
            return true;
        });
    return foundStructure;
}
std::vector<structureItem*> FE::core::getAllStructuresAt(motus::Position pos, double distance)
{
    std::vector<structureItem*> foundStructures;
    double latRadius = (distance / R) * RAD_TO_DEG;
    double cosLat = std::cos(pos.lat / RAD_TO_DEG);
    double lonRadius = latRadius / std::max(std::abs(cosLat), 1e-6);

    double min[2] = {
        pos.lat - latRadius,
        pos.lon - lonRadius
    };

    double max[2] = {
        pos.lat + latRadius,
        pos.lon + lonRadius
    };

    structuresTree.Search(
        min, max,
        [&foundStructures, pos, distance](structureItem* val) -> bool {
            double actualDistance = motus::GeoOp::distance(
                pos.lat, pos.lon,
                val->min[0], val->min[1]);
            if (actualDistance < distance) {
                foundStructures.push_back(val);
                return false;
            }
            return true;
        });
    return foundStructures;
}

float FE::core::dmgVal(warhead_type wh, float distance, float payloadSize)
{
    switch ((warhead_type)wh) {
    case HIGH_EXPLOSIVE:
        return ((payloadSize * 2) / distance) * distance;
    case HEAT:
        return ((payloadSize * 0.8) / distance) * 0.4;
    default:
        return 1.0;
    }
}

void FE::core::damageEvent(
    motus::Position pos,
    float blastRadiusMeters,
    missileItem& msl)
{
    if (blastRadiusMeters <= 0.0f) {
        return;
    }

    constexpr double EARTH_RADIUS_METERS = 6378137.0;

    double latRadius = (blastRadiusMeters / EARTH_RADIUS_METERS)
        * (180.0 / M_PI);

    double cosLat = std::cos(pos.lat * M_PI / 180.0);
    if (std::abs(cosLat) < 1e-10) {
        std::cerr << "Blast longitude bounds undefined near pole\n";
        return;
    }

    double lonRadius = (blastRadiusMeters / (EARTH_RADIUS_METERS * cosLat))
        * (180.0 / M_PI);

    double min[2] = {
        pos.lat - latRadius,
        pos.lon - lonRadius
    };

    double max[2] = {
        pos.lat + latRadius,
        pos.lon + lonRadius
    };

    std::cout << "\nExplosion at: "
              << pos.lat << ", " << pos.lon
              << "\nBlast radius: " << blastRadiusMeters << " m\n";

    int candidates = structuresTree.Search(
        min,
        max,
        [&pos, blastRadiusMeters, &msl](structureItem* val) {
            double structureLat = (val->min[0] + val->max[0]) / 2.0;
            double structureLon = (val->min[1] + val->max[1]) / 2.0;
            double d = motus::GeoOp::distance(
                pos.lat,
                pos.lon,
                structureLat,
                structureLon);

            std::cout << "Checking " << val->subId
                      << ": distance = " << d << " m\n";
            if (d > blastRadiusMeters) {
                return true;
            }
            float damage = FE::core::dmgVal(
                msl.wh,
                static_cast<float>(d),
                msl.payload);

            val->HP = std::max(0.0f, val->HP - damage);

            std::cout << "STRUCTURE HIT: " << val->subId
                      << "\nDamage: " << damage
                      << "\nRemaining HP: " << val->HP
                      << '\n';

            return true;
        });

    std::cout << "R-tree candidates found: " << candidates << '\n';
}

#include "FE_core.hpp"
#include "FE_entities.hpp"
#include "FE_structures.hpp"
#include "entities/FE_missile.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <unordered_map>

using SamTree = RTree<structureItem*, double, 2, double, MAX_NODES>;
// Secondary index containing only SAMs owned by each player.
std::unordered_map<std::string, std::unique_ptr<SamTree>> samTreesByOwner;
RTree<player*, double, 2> playerTree;

auto FE::core::getRtree()
{
    return &(samTreesByOwner);
}

void FE::core::insertStructure(double a, double b, float hp,
    std::string id, std::string own, int type)
{
    structureItem* newStr = nullptr;

    switch (type) {
    case SAM_SITE:
        newStr = new SAM_site;
        break;
    case MISSILE_SITE:
        newStr = new missile_site;
        break;
    default:
        newStr = new structureItem;
        break;
    }
    newStr->min[0] = a; // lat
    newStr->max[0] = a;
    newStr->min[1] = b; // lon
    newStr->max[1] = b;
    newStr->HP = hp;
    newStr->ownerId = own;
    newStr->subId = id;
    newStr->structure = structure_type(type);
    structuresTree.Insert(newStr->min, newStr->max, newStr);
    mapStructures.insert({ id, newStr });
    if (newStr->structure == SAM_SITE) {
        auto& ownerTree = samTreesByOwner[own];
        if (!ownerTree) {
            ownerTree = std::make_unique<SamTree>();
        }
        ownerTree->Insert(newStr->min, newStr->max, newStr);
    }
}

void FE::core::addPlayer(std::string ID, motus::Position Position)
{
    player* newPlayer = new player(ID, Position);
    playerMap[ID] = newPlayer;
    double* min = new double_t[2] { Position.lat, Position.lon };
    double* max = new double_t[2] { Position.lat, Position.lon };
    playerTree.Insert(min, max, newPlayer);
    delete[] min;
    delete[] max;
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
    bool found = structuresTree.Search(temp->min, temp->max, FE::core::searchAndStop) > 0;
    delete temp;
    return found;
}
missileEntity* FE::core::isMissileWithinBB(motus::Position pos, double distance)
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
    missileEntity* foundMissile = nullptr;

    missilesTree.Search(min, max, [&pos, &foundMissile, distance](missileEntity* msl) -> bool {
        double actualDistance = R * GEO.angularDistanceTo(pos, msl->mslObj->position);
        if (actualDistance <= distance) {
            foundMissile = msl;
        }
        return true;
    });
    return foundMissile;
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

    structureItem* foundStructure = nullptr;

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
std::vector<std::string> FE::core::getAllStructuresAt(motus::Position pos, double distance)
{
    std::vector<std::string> foundStructures;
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
            if (actualDistance <= distance) {
                foundStructures.push_back(val->subId);
            }
            return true;
        });
    return foundStructures;
}

std::vector<structureItem*> FE::core::getNearestSAMs(
    motus::Position pos, const std::string& ownerId, double maxDistance)
{
    std::vector<structureItem*> result;
    auto ownerTree = samTreesByOwner.find(ownerId);
    if (ownerTree == samTreesByOwner.end()) {
        return result;
    }

    // Query only this owner's SAM tree. The owner's nearest SAM may be on
    // another continent; no latitude/longitude window is used.
    const double point[2] = { pos.lat, pos.lon };
    ownerTree->second->NNSearch(point, point,
        [&result, pos, maxDistance](structureItem* candidate, double) {
            const double distance = motus::GeoOp::distance(
                pos.lat, pos.lon, candidate->min[0], candidate->min[1]);
            if (maxDistance < 0.0 || distance <= maxDistance) {
                result.push_back(candidate);
            }
            // Keep searching: RTree's priority is coordinate-box distance,
            // while the exact distance check is spherical, especially near
            // the poles or the longitude wraparound.
            return true;
        });
    return result;
}

bool FE::core::tryNearestSAMs(
    motus::Position pos, const std::string& ownerId,
    const std::function<bool(structureItem*)>& trySAM)
{
    auto ownerTree = samTreesByOwner.find(ownerId);
    if (ownerTree == samTreesByOwner.end()) {
        return false;
    }

    const double point[2] = { pos.lat, pos.lon };
    bool intercepted = false;
    ownerTree->second->NNSearch(point, point,
        [&intercepted, &trySAM](structureItem* candidate, double) {
            if (trySAM(candidate)) {
                intercepted = true;
                return false;
            }
            return true;
        });
    return intercepted;
}

float FE::core::dmgVal(warhead_type wh, float distance, float payloadSize)
{
    if (distance <= 0.0f) {
        return payloadSize; // ground zero: full payload damage
    }
    switch (int(wh)) {
    case HIGH_EXPLOSIVE:
        return payloadSize;
    case HEAT:
        return ((payloadSize * 0.8f) / distance) * 0.4f;
    default:
        return 1000.0f;
    }
}

void FE::core::damageEvent(
    motus::Position pos,
    short ID)
{

    auto mslIt = missileTypes.find(ID);
    if (mslIt == missileTypes.end()) {
        return;
    }
    float blastRadiusMeters = mslIt->second->blastRaduis;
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

    std::vector<structureItem*> destroyed;
    int candidates = structuresTree.Search(
        min,
        max,
        [&pos, blastRadiusMeters, &mslIt, &destroyed](structureItem* val) {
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
                mslIt->second->warhead,
                static_cast<float>(d),
                mslIt->second->payload);

            val->HP = std::max(0.0f, val->HP - damage);

            std::cout << "STRUCTURE HIT: " << val->subId
                      << "\nDamage: " << damage
                      << "\nRemaining HP: " << val->HP
                      << '\n';
            if (val->HP <= 0) {
                destroyed.push_back(val);
            }
            return true;
        });

    // Remove destroyed structures after the search completes. Mutating the
    // RTree from inside its own Search callback is undefined behavior.
    for (structureItem* val : destroyed) {
        structuresTree.Remove(val->min, val->max, val);
        auto sit = mapStructures.find(val->subId);
        if (sit != mapStructures.end()) {
            if (sit->second->structure == SAM_SITE) {
                auto oit = samTreesByOwner.find(sit->second->ownerId);
                if (oit != samTreesByOwner.end() && oit->second) {
                    oit->second->Remove(val->min, val->max, val);
                }
            }
            delete sit->second;
            mapStructures.erase(sit);
        }
    }

    std::cout << "R-tree candidates found: " << candidates << '\n';
}

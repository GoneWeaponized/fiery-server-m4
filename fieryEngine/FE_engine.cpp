#include "FE_engine.hpp"
#include "FEmodules/FE_core.hpp"
#include "FEmodules/FE_entities.hpp"
#include "FEmodules/FE_structures.hpp"
#include "FEmodules/entities/FE_missile.hpp"
#include "GeoOp.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <unordered_map>

using GObj = motus::GenericGeoObject;
using Geo = motus::GeoOp;
using Position = motus::Position;

std::chrono::seconds tickRate = std::chrono::seconds(1);
std::atomic<bool> simulationRunning { true };
std::mutex geoObjMutex;
Geo geo;

// void FE::engine::addMissile(std::string subId, double pos[], double dest[],
//     float speed, short payload, short warhead, float blastRadius, std::string own)
// {
//     GObj* newObj = new GObj;
//     newObj->startPosition.lat = pos[0];
//     newObj->startPosition.lon = pos[1];
//     newObj->position = newObj->startPosition;
//     newObj->targetPosition.lat = dest[0];
//     newObj->targetPosition.lon = dest[1];
//     newObj->id = subId;
//     newObj->totalAngularDistance = geo.angularDistanceTo(newObj->position, newObj->targetPosition);
//     newObj->bearing = geo.bearingTo(newObj->startPosition, newObj->targetPosition);
//     newObj->angularDistanceCovered = 0.0;
//     newObj->speed = speed;
//     {
//         std::lock_guard<std::mutex> lock(geoObjMutex);
//
//         FE::core::addMsl(
//             static_cast<warhead_type>(warhead), payload, newObj->speed, blastRadius, *newObj, own);
//     }
// }
void createMissile(short mslType, Position startPos, Position targetPos, double totalAngularDistanceCovered, std::string ID, std::string Owner, bool isBeingIntercepted)
{
    GObj* geoMissile = new GObj;
    geoMissile->startPosition = startPos;
    geoMissile->targetPosition = targetPos;
    geoMissile->angularDistanceCovered = totalAngularDistanceCovered;
    geoMissile->totalAngularDistance = geo.angularDistanceTo(startPos, targetPos);
    geoMissile->id = ID;
    geoMissile->bearing = geo.bearingTo(startPos, targetPos);
    geoMissile->speed = missileTypes.count(mslType) ? missileTypes[mslType]->speed : 0;
    geoMissile->position = geo.getPosition(*geoMissile);
    missileEntity* missile = new missileEntity(mslType, geoMissile, Owner, isBeingIntercepted);
    {
        std::lock_guard<std::mutex> lock(geoObjMutex);
        trueMissileMap.insert({ ID, missile });
        std::cout << "added: " << missile->mslObj->id << std::endl;
    }

} // makes a missile that is already existing as an entity aka already flying
void FE::engine::removeFromMap(std::string key)
{
    {
        std::lock_guard<std::mutex> lock(geoObjMutex);
        auto it = trueMissileMap.find(key);
        if (it != trueMissileMap.end()) {
            delete it->second;
            trueMissileMap.erase(it);
        }
    }
}

void FE::engine::stopEngine() { simulationRunning = false; }

void FE::engine::startEngine()
{
    simulationRunning = true;
    while (simulationRunning) {
        {
            std::lock_guard<std::mutex> lock(geoObjMutex);
            for (auto& it : trueMissileMap) {
                if (it.second->mslObj->angularDistanceCovered >= (it.second->mslObj->totalAngularDistance)) {
                    std::cout << "funny\n";
                    FE::core::damageEvent(it.second->mslObj->targetPosition, (it.second->missileType));
                    it.second->mslObj->onDestroy();
                    removeFromMap(it.second->mslObj->id);
                    continue;
                }
                it.second->tick();
                std::cout << it.second->mslObj->angularDistanceCovered << std::endl;
            }
        }
        std::this_thread::sleep_for(tickRate);
    }
    std::cout << "\n ==== ENGINE STOPPING ==== \n";
}

int main()
{
    std::cout << "Start of main" << std::endl;
    ;
    defineMslType(0, 22000, 400.0, 2, 500.0, 300.0);
    std::cout << "Added missile I guess?\n"
              << missileTypes.at(0)->range << std::endl;
    FE::core::addPlayer("a", motus::Position { 23.0, 23.8 });
    std::cout << playerMap["a"]->id << std::endl;
    FE::core::addPlayer("b", motus::Position { 23.0, 23.8 });
    FE::core::insertStructure(23.0, 23.5, 100, "1", "a", 6);
    static_cast<FE::missile_site*>(mapStructures.at("1"))->addMissile(0, 5);
    std::cout << static_cast<FE::missile_site*>(mapStructures.at("1"))->storedMissiles.at(0) << std::endl;
    for (int i = 0; i < 6; i++) {
        if (static_cast<FE::missile_site*>(mapStructures.at("1"))->launchAt(0, { 23.0, 23.5043 })) {
            std::cout << "YES\n";
        } else {
            std::cout << "NO!\n";
        }
    }
    std::cout << static_cast<FE::missile_site*>(mapStructures.at("1"))->storedMissiles.at(0) << std::endl;
    // std::cout << mapStructures.find("1")->second->structure << std::endl;
    // if (FE::missileInterface::launchMissile(0, motus::Position { 43.0, 23.8 }, motus::Position { 23.0, 23.5 }, "a")) {
    //     std::cout << "can launch." << std::endl;
    // } else {
    //     std::cout << "Fuck, can't launch." << std::endl;
    // }
    std::cout
        << trueMissileMap.size() << std::endl;
    FE::engine::startEngine();

    return 0;
}

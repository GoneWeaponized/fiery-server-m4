// This C++ program will contain the game code that runs on the server side.
// and hene, it will include how certain things work.

#include "FEmodules/FE_causation.hpp"
#include "FEmodules/FE_core.hpp"
#include "FEmodules/FE_entities.hpp"
#include "FEmodules/FE_structures.hpp"
#include "FEmodules/entities/FE_missile.hpp"
#include "FEmodules/interfaces/FE_interceptorLauncher.hpp"
#include "FEmodules/interfaces/FE_missileLauncher.hpp"
#include <chrono>
#include <iostream>
#include <thread>

bool SAM_shouldIntercept_default(missileEntity& missile, FE::SAM_site& SAM)
{
    SAM.interceptorEngagementRecalc();
    // Missile Flies. It sees if it can touch a SAM site
    if (missile.threatens.empty()) {
        return false;
    }
    // if already being intercepted, don't bother launching another.
    if (missile.isBeingIntercepted) {
        return false;
    }

    return false;
}

void tick()
{
    // every tick, do something.
    // intercepters move and delete the destroyed targets.
    // log destruction
    for (auto intercepter = interceptors.begin(); intercepter != interceptors.end();) {
        interceptorEntity* current = intercepter->second;
        if (current->interceptorObj->angularDistanceCovered >= current->interceptorObj->totalAngularDistance) {
            std::cout << "Interceptor reached target: " << current->interceptorObj->getPositionThis()->position.lat << ", " << current->interceptorObj->position.lon << std::endl;
            delete trueMissileMap.at(current->targetId);
            trueMissileMap.erase(current->targetId);
            delete intercepter->second;
            intercepter = interceptors.erase(intercepter);

            continue;
        }
        if (!current->threatens.empty()) {
            current->tick();
            std::cout << "INT: " << current->interceptorObj->getPositionThis()->position.lat << ", " << current->interceptorObj->position.lon << std::endl;
        } else {
            delete intercepter->second;
            intercepter = interceptors.erase(intercepter);

            continue;
        }
    }
    for (auto missiles = trueMissileMap.begin(); missiles != trueMissileMap.end();) {
        missileEntity* current = missiles->second;
        if (current->mslObj->angularDistanceCovered >= current->mslObj->totalAngularDistance) {
            FE::core::damageEvent(current->mslObj->targetPosition, current->missileType);
            delete missiles->second;
            trueMissileMap.erase(missiles);
        } else {
            missiles->second->tick();
            std::cout << "MSL: " << current->mslObj->getPositionThis()->position.lat << ", " << current->mslObj->position.lon << std::endl;
        }
        ++missiles;
    }
}

void beginGameLoop(std::chrono::microseconds tickrate)
{
    while (true) {
        std::chrono::time_point begin = std::chrono::steady_clock::now();
        tick();
        std::chrono::time_point elapsed = std::chrono::steady_clock::now();
        std::this_thread::sleep_for(std::chrono::duration_cast<std::chrono::milliseconds>(tickrate - (elapsed - begin)));
    }
}

int main()
{
    FE::core::addPlayer("A", { 0.0, 3.0 });
    std::cout << "Added player: " << playerMap.find("A")->second->id << std::endl;
    FE::core::insertStructure(0.0, 3.0, 100, "X", "A", 2);
    defineMslType(0, 22000, 500, HIGH_EXPLOSIVE, 1000, 45);
    defineInterceptorType(0, 1000000, KINETIC, 760);
    FE::missileInterface::launchMissile(0, { 0.0, 0.0 }, { 0.0, 3.0 }, "A");
    std::cout << "targets: " << trueMissileMap.begin()->second->threatens.size() << std::endl;
    std::cout << FE::interceptorInterface::canIntercept(*trueMissileMap.begin()->second, { 0.0, 3.004 }, 0, false, "A") << std::endl;
    std::cout << FE::causation::checkForThreat(*trueMissileMap.begin()->second) << std::endl;
    std::cout << "\ntarget: " << interceptors.begin()->second->interceptorObj->angularDistanceCovered << std::endl;
    beginGameLoop(std::chrono::microseconds(3000));
    return 0;
}

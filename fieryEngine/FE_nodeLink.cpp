#include "FE_engine.hpp"
#include "FEmodules/FE_core.hpp"
#include "GeoOp.hpp"
#include <cstdint>
#include <mutex>
#include <napi.h>
#include <thread>

extern std::mutex geoObjMutex;

std::mutex mtx;
std::thread* engineThread = nullptr;
Napi::ThreadSafeFunction updateStructureCallback;

Napi::Value getStructures(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();
    uint32_t index = 0;
    Napi::Array structuresUpdatedArray = Napi::Array::New(env);
    std::lock_guard<std::mutex> lock(geoObjMutex);
    for (auto& it : mapStructures) {
        Napi::Object structureItem = Napi::Object::New(env);

        structureItem.Set(Napi::String::New(env, "id"), Napi::String::New(env, it.second->subId));
        structureItem.Set(Napi::String::New(env, "hp"), Napi::Number::New(env, it.second->HP));
        // structureItem.Set(Napi::String::New(env, "latmin"), Napi::Number::New(env, it.second->min[0]));
        // structureItem.Set(Napi::String::New(env, "latmax"), Napi::Number::New(env, it.second->max[0]));
        // structureItem.Set(Napi::String::New(env, "longMin"), Napi::Number::New(env, it.second->min[1]));
        // structureItem.Set(Napi::String::New(env, "longMax"), Napi::Number::New(env, it.second->max[1]));
        structuresUpdatedArray.Set(index++, structureItem);
    }
    return structuresUpdatedArray;
}
// Napi::Value getMissile(const Napi::CallbackInfo& info)
// {
//     Napi::Env env = info.Env();
//     uint32_t index = 0;
//     Napi::Array missileJSObjectArray = Napi::Array::New(env);
//     std::lock_guard<std::mutex> lock(geoObjMutex);
//     for (auto& it : missileMap) {
//         Napi::Object mslItem = Napi::Object::New(env);
//
//         mslItem.Set(Napi::String::New(env, "id"), Napi::String::New(env, it.second->missileObject.id));
//         const auto& object = it.second->missileObject;
//         mslItem.Set(Napi::String::New(env, "lat"), Napi::Number::New(env, object.position.lat));
//         mslItem.Set(Napi::String::New(env, "lon"), Napi::Number::New(env, object.position.lon));
//         mslItem.Set(Napi::String::New(env, "slat"), Napi::Number::New(env, object.startPosition.lat));
//         mslItem.Set(Napi::String::New(env, "slon"), Napi::Number::New(env, object.startPosition.lon));
//         mslItem.Set(Napi::String::New(env, "dlat"), Napi::Number::New(env, object.targetPosition.lat));
//         mslItem.Set(Napi::String::New(env, "dlon"), Napi::Number::New(env, object.targetPosition.lon));
//         mslItem.Set(Napi::String::New(env, "speed"), Napi::Number::New(env, it.second->speed));
//         mslItem.Set(Napi::String::New(env, "payload"), Napi::Number::New(env, it.second->payload));
//         mslItem.Set(Napi::String::New(env, "blastRadius"), Napi::Number::New(env, it.second->blastRadius));
//         mslItem.Set(Napi::String::New(env, "warhead"), Napi::Number::New(env, it.second->wh));
//         mslItem.Set(Napi::String::New(env, "owner"), Napi::String::New(env, it.second->owner));
//         mslItem.Set(Napi::String::New(env, "complete"), Napi::Boolean::New(env, object.angularDistanceCovered >= object.totalAngularDistance));
//         missileJSObjectArray.Set(index++, mslItem);
//     }
//     return missileJSObjectArray;
// }
// USE OBTAIN MISSILES!!!! THE ABOVE METHOD IS FOR OLDER MISSILES!
Napi::Value obtainMissiles(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();
    uint32_t index = 0;
    Napi::Array missileJSObjectArray = Napi::Array::New(env);
    std::lock_guard<std::mutex> lock(geoObjMutex);
    for (auto& it : trueMissileMap) {
        Napi::Object mslItem = Napi::Object::New(env);
        const auto& missile = it.second;
        mslItem.Set("ID", Napi::Number::New(env, missile->missileType));
        mslItem.Set("angularDistanceCovered", Napi::Number::New(env, missile->mslObj->angularDistanceCovered));
        mslItem.Set("totalAngularDistance", Napi::Number::New(env, missile->mslObj->totalAngularDistance));
        Napi::Array tl = Napi::Array::New(env);
        tl.Set(1, Napi::Number::New(env, missile->mslObj->targetPosition.lat));
        tl.Set(2, Napi::Number::New(env, missile->mslObj->targetPosition.lon));
        mslItem.Set("targetLocation", tl);
        Napi::Array ll = Napi::Array::New(env);
        ll.Set(1, Napi::Number::New(env, missile->mslObj->startPosition.lat));
        ll.Set(2, Napi::Number::New(env, missile->mslObj->startPosition.lon));
        mslItem.Set("launchLocation", ll);
        mslItem.Set("isBeingIntercepted", Napi::Boolean::New(env, missile->isBeingIntercepted));
        mslItem.Set("ownedBy", Napi::String::New(env, missile->ownerId));
        mslItem.Set("subId", Napi::String::New(env, missile->mslObj->id));
    }
    return missileJSObjectArray;
}

Napi::Boolean startTicking(const Napi::CallbackInfo& inf)
{
    Napi::Env env = inf.Env();
    try {
        if (engineThread != nullptr)
            return Napi::Boolean::New(env, true);
        engineThread = new std::thread([]() { FE::engine::startEngine(); });
        engineThread->detach();
    } catch (const std::exception& e) {
        Napi::Error::New(env, e.what()).ThrowAsJavaScriptException();
        return Napi::Boolean::New(env, false);
    }
    return Napi::Boolean::New(env, true);
}
Napi::Boolean removeMissile(const Napi::CallbackInfo& info)
{
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsString())
        return Napi::Boolean::New(env, false);
    FE::engine::removeFromMap(info[0].As<Napi::String>().Utf8Value());
    return Napi::Boolean::New(env, true);
}
Napi::Boolean getDistanceFromStructure(const Napi::CallbackInfo& info) // takes Position p and searches in the RTree for a structure then checks for the distance between location and structure
{
    Napi::Env env = info.Env();
    std::lock_guard<std::mutex> lock(geoObjMutex);
    motus::Position p = { info[0].As<Napi::Number>(), info[1].As<Napi::Number>() };
    return Napi::Boolean::New(env, FE::core::isWithinBB(p, info[2].As<Napi::Number>()));
}
Napi::Boolean addStuctureCpp(const Napi::CallbackInfo& inf)
{
    Napi::Env env = inf.Env();
    // letting arg 0 = subid, 1 = owner, 2 = hp, 3 = lat, 4 = long, 5 = type
    Napi::String id = inf[0].As<Napi::String>();
    Napi::String own = inf[1].As<Napi::String>();
    Napi::Number hp = inf[2].As<Napi::Number>();
    Napi::Number a = inf[3].As<Napi::Number>();
    Napi::Number b = inf[4].As<Napi::Number>();
    Napi::Number type = inf[5].As<Napi::Number>();
    std::lock_guard<std::mutex> lock(geoObjMutex);
    try {
        FE::core::insertStructure(a, b, hp, id, own, type);
    } catch (int e) {
        return Napi::Boolean::New(env, false);
    }
    return Napi::Boolean::New(env, true);
}

Napi::Object Init(Napi::Env env, Napi::Object exports)
{
    // exports.Set(Napi::String::New(env, "addMissile"),
    //     Napi::Function::New(env, addMissile));
    exports.Set(Napi::String::New(env, "startEngine"),
        Napi::Function::New(env, startTicking));
    exports.Set(Napi::String::New(env, "addStr"),
        Napi::Function::New(env, addStuctureCpp));
    exports.Set(Napi::String::New(env, "isInBB"), Napi::Function::New(env, getDistanceFromStructure));
    // exports.Set(Napi::String::New(env, "getMissile"), Napi::Function::New(env, getMissile));
    exports.Set(Napi::String::New(env, "removeMissile"), Napi::Function::New(env, removeMissile));
    exports.Set(Napi::String::New(env, "getStructures"), Napi::Function::New(env, getStructures));
    return exports;
}

NODE_API_MODULE(addon, Init)

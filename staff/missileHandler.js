const fs = require('fs');
const path = require('path');
const crypto = require('crypto');

const FE = require('../build/Release/FE_engine');
const MISSILES_FILE = path.join(__dirname, '../data/missiles.json');

let state = { stored: [], flying: [] };
if (fs.existsSync(MISSILES_FILE)) {
    try { state = JSON.parse(fs.readFileSync(MISSILES_FILE, 'utf8')); } catch (_) { /* start empty */ }
}
state.stored = Array.isArray(state.stored) ? state.stored : [];
state.flying = Array.isArray(state.flying) ? state.flying : [];

function save() {
    fs.writeFileSync(MISSILES_FILE, JSON.stringify(state, null, 2));
}

function launch({ id = crypto.randomBytes(8).toString('hex'), owner = '', start, target, speed, payload, warhead = 0, blastRadius = 100, typeId = 0 }) {
    if (!start || !target || !Number.isFinite(speed) || speed <= 0) return null;
    const missile = { id, owner, typeId, start, current: start, target, speed, payload: payload || 0, warhead, blastRadius, launchedAt: Date.now() };
    const accepted = FE.addMissile(
        missile.id,
        new Float64Array([start.lat, start.lon]),
        new Float64Array([target.lat, target.lon]),
        missile.speed,
        missile.payload,
        missile.warhead,
        missile.blastRadius,
        missile.owner
    );
    if (!accepted) return null;
    state.flying.push(missile);
    save();
    return missile;
}

function remove(id) {
    try { FE.removeMissile(id); } catch (_) { /* already gone */ }
    state.flying = state.flying.filter(m => m.id !== id);
    save();
}

function sync() {
    let active = [];
    try { active = FE.getMissile(); } catch (_) { return; }
    const byId = new Map(active.map(m => [m.id, m]));
    for (const missile of state.flying) {
        const native = byId.get(missile.id);
        if (native) {
            missile.current = { lat: native.lat, lon: native.lon };
            if (native.complete) {
                missile.current = missile.target;
                try { FE.removeMissile(missile.id); } catch (_) { }
            }
        }
    }
    state.flying = state.flying.filter(m => byId.has(m.id) && !byId.get(m.id).complete);
    save();
    if (state.flying.length) {
        try { require('./worldSnapshot').broadcastMissiles(); } catch (_) { }
    }
}

function getFlying() { return state.flying; }
function getStored() { return state.stored; }
function addStored(owner, typeId, count = 1) {
    const entry = state.stored.find(item => item.owner === owner && item.typeId === typeId);
    if (entry) entry.count += count;
    else state.stored.push({ owner, typeId, count });
    save();
}

function consumeStored(owner, typeId, count = 1) {
    const entry = state.stored.find(item => item.owner === owner && item.typeId === typeId);
    if (!entry || entry.count < count) return false;
    entry.count -= count;
    state.stored = state.stored.filter(item => item.count > 0);
    save();
    return true;
}

function restore() {
    for (const missile of state.flying) {
        try {
            FE.addMissile(
                missile.id,
                new Float64Array([(missile.current || missile.start).lat, (missile.current || missile.start).lon]),
                new Float64Array([missile.target.lat, missile.target.lon]),
                missile.speed,
                missile.payload,
                missile.warhead,
                missile.blastRadius || 100,
                missile.owner
            );
        } catch (error) { console.error('Unable to restore missile', missile.id, error); }
    }
    try { FE.startEngine(); } catch (error) { console.error('Unable to start missile engine', error); }
}

restore();
setInterval(sync, 1000);

module.exports = { launch, remove, sync, getFlying, getStored, addStored, consumeStored, save, restore };

const fs = require('fs');
const path = require('path');

const STORAGE_FILE = path.join(__dirname, '../data/structureResources.json');
let storage = [];
if (fs.existsSync(STORAGE_FILE)) {
    try { storage = JSON.parse(fs.readFileSync(STORAGE_FILE, 'utf8')); } catch (_) { storage = []; }
}

function normalize(entry) {
    return {
        belongsTo: entry.belongsTo || entry.structureId || '',
        owner: entry.owner || '',
        resources: entry.resources || { money: 0, manpower: 0 },
        missiles: Array.isArray(entry.missiles)
            ? entry.missiles.map(m => ({ typeId: Number(m.typeId ?? m.ID ?? 0), count: Number(m.count || 0) })).filter(m => m.count > 0)
            : []
    };
}
storage = storage.map(normalize);

function save() { fs.writeFileSync(STORAGE_FILE, JSON.stringify(storage, null, 2)); }
function ensure(structureId, owner = '') {
    let entry = storage.find(item => item.belongsTo === structureId);
    if (!entry) { entry = normalize({ belongsTo: structureId, owner }); storage.push(entry); save(); }
    else if (owner && !entry.owner) { entry.owner = owner; save(); }
    return entry;
}
function find(structureId) { return storage.find(item => item.belongsTo === structureId); }
function addMissiles(structureId, owner, typeId, count) {
    const entry = ensure(structureId, owner);
    let missile = entry.missiles.find(item => item.typeId === Number(typeId));
    if (!missile) { missile = { typeId: Number(typeId), count: 0 }; entry.missiles.push(missile); }
    missile.count += Number(count); save(); return entry;
}
function consumeMissile(owner, typeId) {
    const entry = storage.find(item => item.owner === owner && item.missiles.some(m => m.typeId === Number(typeId) && m.count > 0));
    if (!entry) return null;
    const missile = entry.missiles.find(item => item.typeId === Number(typeId));
    missile.count -= 1; entry.missiles = entry.missiles.filter(item => item.count > 0); save(); return entry;
}
function sendEntry(socket, entry) {
    const missiles = entry.missiles || [];
    const resources = entry.resources || {};
    const packetSize = 2 + 1 + 16 + 16 + 4 + 4 + 2 + missiles.length * 6;
    const packet = Buffer.alloc(packetSize); let offset = 0;
    packet.writeUInt16BE(packetSize, offset); offset += 2; packet.writeUInt8(10, offset); offset += 1;
    Buffer.from(entry.belongsTo).copy(packet, offset, 0, 16); offset += 16;
    Buffer.from(entry.owner || '').copy(packet, offset, 0, 16); offset += 16;
    packet.writeUInt32BE(Math.max(0, Number(resources.money) || 0) >>> 0, offset); offset += 4;
    packet.writeUInt32BE(Math.max(0, Number(resources.manpower) || 0) >>> 0, offset); offset += 4;
    packet.writeUInt16BE(missiles.length, offset); offset += 2;
    for (const missile of missiles) { packet.writeUInt16BE(Number(missile.typeId) || 0, offset); offset += 2; packet.writeUInt32BE(Math.max(0, Number(missile.count) || 0) >>> 0, offset); offset += 4; }
    socket.write(packet);
}
function sendAll(socket, owner) { for (const entry of storage) if (!owner || entry.owner === owner) sendEntry(socket, entry); }
function getAll() { return storage; }

module.exports = { save, ensure, find, addMissiles, consumeMissile, sendEntry, sendAll, getAll };

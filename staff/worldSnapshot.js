const { Buffer } = require('node:buffer');
const playerHandler = require('./playerHandler');
const buildingHandler = require('./buildingHandler');
const missileHandler = require('./missileHandler');

const initializedSockets = new WeakSet();
const MAX_COUNT = 65535;

function fixedId(value) {
    const out = Buffer.alloc(16);
    Buffer.from(String(value || ''), 'utf8').copy(out, 0, 0, 16);
    return out;
}

function playerBody(player) {
    const name = Buffer.from(player.username || '', 'utf8');
    const body = Buffer.alloc(8 + 8 + 16 + 2 + name.length);
    body.writeDoubleBE(Number(player.entity.lat) || 0, 0);
    body.writeDoubleBE(Number(player.entity.lng) || 0, 8);
    fixedId(player.subId).copy(body, 16);
    body.writeUInt16BE(name.length, 32);
    name.copy(body, 34);
    return body;
}

function structureBody(structure) {
    const name = Buffer.from(structure.name || '', 'utf8');
    const body = Buffer.alloc(16 + 2 + name.length + 16 + 8 + 8 + 1 + 2 + 1 + 1);
    let o = 0;
    fixedId(structure.data.subId).copy(body, o); o += 16;
    body.writeUInt16BE(name.length, o); o += 2;
    name.copy(body, o); o += name.length;
    fixedId(structure.owner).copy(body, o); o += 16;
    body.writeDoubleBE(Number(structure.position.lat) || 0, o); o += 8;
    body.writeDoubleBE(Number(structure.position.long) || 0, o); o += 8;
    body.writeUInt8(Number(structure.type) || 0, o); o += 1;
    body.writeUInt16BE(Math.max(0, Math.min(65535, Number(structure.data.hp) || 0)), o); o += 2;
    body.writeUInt8(structure.data.hasInventory ? 1 : 0, o); o += 1;
    body.writeUInt8(structure.data.isOnline ? 1 : 0, o);
    return body;
}

function missileBody(missile) {
    const id = Buffer.from(missile.id || '', 'utf8');
    const owner = Buffer.from(missile.owner || '', 'utf8');
    const body = Buffer.alloc(2 + id.length + 2 + owner.length + 8 * 6 + 4 + 2 + 1 + 4);
    let o = 0;
    body.writeUInt16BE(id.length, o); o += 2; id.copy(body, o); o += id.length;
    body.writeUInt16BE(owner.length, o); o += 2; owner.copy(body, o); o += owner.length;
    const p = missile.current || missile.start;
    for (const n of [p.lat, p.lon, missile.target.lat, missile.target.lon, missile.start.lat, missile.start.lon]) { body.writeDoubleBE(Number(n) || 0, o); o += 8; }
    body.writeFloatBE(Number(missile.speed) || 0, o); o += 4;
    body.writeUInt16BE(Math.max(0, Math.min(65535, Number(missile.payload) || 0)), o); o += 2;
    body.writeUInt8(Number(missile.warhead) || 0, o); o += 1;
    body.writeFloatBE(Number(missile.blastRadius) || 0, o);
    return body;
}

function buildWorldSnapshot() {
    const players = playerHandler.getPlayers().slice(0, MAX_COUNT);
    const structures = buildingHandler.getStructures().slice(0, MAX_COUNT);
    const missiles = missileHandler.getFlying().slice(0, MAX_COUNT);
    const structureParts = [Buffer.alloc(2)];
    structureParts[0].writeUInt16BE(structures.length, 0);
    const missileParts = [Buffer.alloc(2)];
    missileParts[0].writeUInt16BE(missiles.length, 0);
    const packet = Buffer.concat([Buffer.alloc(5), ...players.map(playerBody), structureParts[0], ...structures.map(structureBody), missileParts[0], ...missiles.map(missileBody)]);
    packet.writeUInt16BE(packet.length, 0); packet.writeUInt8(7, 2); packet.writeUInt16BE(players.length, 3);
    return packet;
}

function buildMissileUpdate() {
    const missiles = missileHandler.getFlying().slice(0, MAX_COUNT);
    const packet = Buffer.concat([Buffer.alloc(5), ...missiles.map(missileBody)]);
    packet.writeUInt16BE(packet.length, 0); packet.writeUInt8(9, 2); packet.writeUInt16BE(missiles.length, 3);
    return packet;
}

function send(socket) { socket.write(buildWorldSnapshot()); initializedSockets.add(socket); }
function broadcast() {
    const packet = buildWorldSnapshot();
    for (const socket of playerHandler.connectedClients.values()) socket.write(packet);
}
function broadcastMissiles() {
    const packet = buildMissileUpdate();
    for (const socket of playerHandler.connectedClients.values()) socket.write(packet);
}
function sendIfNeeded(socket) { if (!initializedSockets.has(socket)) send(socket); }
function clear(socket) { initializedSockets.delete(socket); }

module.exports = { buildWorldSnapshot, buildMissileUpdate, send, broadcast, broadcastMissiles, sendIfNeeded, clear, initializedSockets };

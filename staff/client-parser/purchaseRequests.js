const playerHandler = require('../playerHandler');
const buildingHandler = require('../buildingHandler');
const missileTypes = require('../missiles');
const resourceHandler = require('../resourceHandler');
const structureStorage = require('../structureStorage');

function purchaseMissiles(socket, packet) {
    if (!packet || packet.length < 25) return;
    let offset = 3;
    const uuidLength = packet.readUInt16BE(offset); offset += 2;
    if (uuidLength < 1 || offset + uuidLength + 20 > packet.length) return;
    const uuid = packet.toString('utf8', offset, offset + uuidLength); offset += uuidLength;
    const structureId = packet.toString('utf8', offset, offset + 16).replace(/\0+$/, ''); offset += 16;
    const typeId = packet.readUInt16BE(offset); offset += 2;
    const count = packet.readUInt16BE(offset);
    const player = playerHandler.findPlayerByUUID(uuid);
    const structure = buildingHandler.getStructures().find(item => item.data.subId === structureId);
    const missile = missileTypes.getMissileType(typeId);
    if (!player || !structure || structure.owner !== player.subId || !missile || count < 1) return;
    const unitCost = Number(missile.cost);
    if (!Number.isFinite(unitCost) || unitCost < 0) return;
    const totalCost = unitCost * count;
    if (!resourceHandler.deductResource(uuid, totalCost)) { const error = Buffer.alloc(3); error.writeUInt16BE(3, 0); error.writeUInt8(6, 2); socket.write(error); return; }
    const entry = structureStorage.addMissiles(structureId, player.subId, typeId, count);
    resourceHandler.sendResources(socket, uuid);
    structureStorage.sendEntry(socket, entry);
}

module.exports = { purchaseMissiles };

const playerHandler = require('../playerHandler');
const missileTypes = require('../missiles');
const missileHandler = require('../missileHandler');
const worldSnapshot = require('../worldSnapshot');
const structureStorage = require('../structureStorage');

function launch(socket, packet) {
    let offset = 3;
    const uuidLength = packet.readUInt16BE(offset); offset += 2;
    const uuid = packet.toString('utf8', offset, offset + uuidLength); offset += uuidLength;
    const typeId = packet.readUInt16BE(offset); offset += 2;
    const lat = packet.readDoubleBE(offset); offset += 8;
    const lon = packet.readDoubleBE(offset);
    const player = playerHandler.findPlayerByUUID(uuid);
    const type = missileTypes.getMissileType(typeId);
    if (!player || !type) return;
    const storageEntry = structureStorage.consumeMissile(player.subId, typeId);
    if (!storageEntry) {
        const error = Buffer.alloc(3); error.writeUInt16BE(3, 0); error.writeUInt8(6, 2); socket.write(error); return;
    }
    const missile = missileHandler.launch({
        owner: player.subId,
        typeId,
        start: { lat: Number(player.entity.lat), lon: Number(player.entity.lng) },
        target: { lat, lon },
        speed: type.speed,
        payload: type.payload,
        warhead: type.warhead,
        blastRadius: type.blastRadius
    });
    if (missile) {
        structureStorage.sendEntry(socket, storageEntry);
        worldSnapshot.broadcast();
    } else {
        structureStorage.addMissiles(storageEntry.belongsTo, storageEntry.owner, typeId, 1);
    }
}

module.exports = { launch };

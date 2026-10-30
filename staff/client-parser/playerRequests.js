const { Buffer } = require('node:buffer');
const registration = require('../registration');
const playerHandler = require('../playerHandler');
const worldSnapshot = require('../worldSnapshot');
const resourceHandler = require('../resourceHandler');
const structureStorage = require('../structureStorage');



function makePlayerEntry(socket, pakket) {
    let offset = 3;
    const usernameLength = pakket.readUInt16BE(offset);
    offset += 2;

    const username = pakket.toString(
        'utf8',
        offset,
        offset + usernameLength
    );
    offset += usernameLength;

    const lat = pakket.readDoubleBE(offset);
    offset += 8;

    const long = pakket.readDoubleBE(offset);
    console.log("Krakey LOG START:\n");
    console.log(username);
    console.log(lat);
    console.log(long);
    console.log("Krakey LOG END\n\n");
    registration.createPlayer(socket, lat, long, username);
}

function updateLoc(socket, pakket) {
    const lat = pakket.readDoubleBE(3);
    const long = pakket.readDoubleBE(11);

    const idLength = pakket.readInt32BE(19);
    const uuid = pakket.toString(
        'utf8',
        23,
        23 + idLength
    );
    playerHandler.registerSocket(uuid, socket);

    playerHandler.updateOldPlayer(lat, long, uuid);
    if (playerHandler.findPlayerByUUID(uuid)) {
        if (!worldSnapshot.initializedSockets.has(socket)) {
            worldSnapshot.send(socket);
            resourceHandler.sendResources(socket, uuid);
            const player = playerHandler.findPlayerByUUID(uuid);
            structureStorage.sendAll(socket, player && player.subId);
        }
        else playerHandler.broadcastPlayerUpdate(uuid);
    }
}
module.exports = {makePlayerEntry, updateLoc};

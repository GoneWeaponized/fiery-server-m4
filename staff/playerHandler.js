const fs = require('fs');
const { Buffer } = require('node:buffer');
const path = require("path");
const connectedClients = new Map();
const mappedClients = new Map();

function registerSocket(uuid, socket) {
    connectedClients.set(uuid, socket);
	mappedClients.set(socket, uuid);
}

function unregisterSocket(uuid, socket) {
    connectedClients.delete(uuid);
	mappedClients.delete(socket);
}


const PLAYERS_FILE = path.join(__dirname,"../data/players.json");

let players = [];

if (fs.existsSync(PLAYERS_FILE)){
    players = JSON.parse(fs.readFileSync(PLAYERS_FILE,"utf8"));
}

function savePlayers(){
	fs.writeFileSync(PLAYERS_FILE,JSON.stringify(players,null,2));
}

function findPlayerByName(username){
	const clean = username.trim().toLowerCase();
	return players.some(p => p.username.trim().toLowerCase() === clean);
}

function findPlayerByUUID(uuid){
	return players.find(p => p.uuid === uuid);
}

function getPlayers(){
	return players;
}

function playerPacket(player) {
	const nameBuf = Buffer.from(player.username || '', 'utf8');
	const packetSize = 37 + nameBuf.length;
	const temp = Buffer.alloc(packetSize);
	temp.writeUInt16BE(packetSize, 0);
	temp.writeUInt8(1, 2);
	temp.writeDoubleBE(Number(player.entity.lat) || 0, 3);
	temp.writeDoubleBE(Number(player.entity.lng) || 0, 11);
	temp.write(player.subId || '', 19, 16, 'utf8');
	temp.writeUInt16BE(nameBuf.length, 35);
	nameBuf.copy(temp, 37);
	return temp;
}

function broadcastPlayerUpdate(uuid) {
	const player = findPlayerByUUID(uuid);
	if (!player) return;
	const packet = playerPacket(player);
	for (const socket of connectedClients.values()) socket.write(packet);
}

function addPlayer(player, uuid){
	players.push(player);
	savePlayers();
	console.log(player.username + " -> Has been added. with UUID: " + uuid);
}

// ========================================== PLAYER EVENTS ===================================================

// function purchaseEvent(socket, lat, long, request, uuid) {
// 	const requester = findPlayerByUUID(uuid);
// 	if (!requester) {
// 		console.log("requester not found for " + uuid)
// 		return;
// 	}
// 	const player = findPlayerByUUID(uuid);
//
// 	if(!player) return;
//
// 	validateReq(uuid, request, lat, long, socket);
// }

function updateOldPlayer(lat, long ,uuid) {
	const requester = findPlayerByUUID(uuid);
	if (!requester) {
		console.log("requester not found for " + uuid)
		return;
	}
	const player = findPlayerByUUID(uuid);

	if(!player) return;

	player.entity.lat = lat;
	player.entity.lng = long;

	//savePlayers();
}
// =============== FUNCTIONS THAT SEND TO CLIENT =====================

function getMyData(socket, uuid) {
	let me = findPlayerByUUID("f28fb523-a082-4184-9591-be4959c939b2");
	let buffer = Buffer.alloc(19);
	let offset = 0;
	buffer.writeUInt16BE(buffer.length, offset);
	offset += 2;
	buffer.writeUInt8(13, offset);
	offset +=1;
	buffer.write(me.subId, offset, 16);
	let a = buffer.toString('utf8', offset, offset + 16);
	console.log(a);
}
function getPlayersClient(socket, tuuid) {
	for (const player of players) {
		socket.write(playerPacket({ ...player, subId: player.uuid === tuuid ? tuuid.substring(0, 16) : player.subId }));
	}
}

// =================== CLI STUFF AND OUTPUTS ==================

console.log("RESOLVED PATH:", fs.realpathSync(PLAYERS_FILE));
console.log("PLAYERS LOADED AT START:", players.length);

// =================== UTILITY FUNCTIONS ======================


function listPlayers() {
	console.log("\n====== LISTING PLAYERS ======\n");
	for (const player of players) {
		console.log(`${player.username.padEnd(20)} | SubID: [${player.subId}]`);
	}
	console.log("\n====== END OF PLAYERS LIST ======\n");
}

function playerInfo(username) {

	console.log(`information of \'${username}\' : \n`);
	for (const player of players) {
		if (player.username === username) {
			console.log("UUID: " + player.uuid);
			console.log("lat: " + JSON.parse(player.entity.lat));
			console.log("long: " + JSON.parse(player.entity.lng + "\n"));
			break;
		}
	}
}

function printMap() {
	console.log("--- Connected Client IPs ---");
	for (const [socket, uuid] of mappedClients.entries()) {
		// socket.remoteAddress contains the client's IP address
		const ip = socket.remoteAddress;
		console.log(`UUID: ${uuid} -> IP: ${ip}`);
	}
	console.log("----------------------------");
}

function broadcast(packet) {

    for (const socket of connectedClients.values()) {
        socket.write(packet);
    }
}

function sendAmbientEvent(event) {

    const message = Buffer.from(event.message, "utf8");

    const packetSize = 38 + message.length;

    const packet = Buffer.alloc(packetSize);

    let offset = 0;

    packet.writeUInt16BE(packetSize, offset);
    offset += 2;

    packet.writeUInt8(event.typeId, offset);
	offset += 1;

    packet.writeUInt8(event.id, offset);
    offset++;

	packet.writeUInt32BE(event.instanceId, offset);
	offset += 4;

    packet.writeDoubleBE(event.lat, offset);
    offset += 8;

    packet.writeDoubleBE(event.lng, offset);
    offset += 8;

    packet.writeUInt32BE(event.radius, offset);
    offset += 4;

    packet.writeUInt32BE(event.reward, offset);
    offset += 4;

    packet.writeUInt32BE(event.duration, offset);
    offset += 4;

    packet.writeUInt16BE(message.length, offset);
    offset += 2;

    message.copy(packet, offset);

    broadcast(packet);

}

module.exports = {
	getPlayersClient,
	getPlayers,
	broadcastPlayerUpdate,
	connectedClients,
	mappedClients,
	updateOldPlayer,
	listPlayers,
	findPlayerByName,
	playerInfo,
	addPlayer,
	savePlayers,
	findPlayerByUUID,
	registerSocket,
    unregisterSocket,
    broadcast,
    sendAmbientEvent,
	getMyData,
	printMap
};


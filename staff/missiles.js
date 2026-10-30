// short ID, int range, float payload, warhead_type warhead,
// float blastRaduis, float speed
const wahreads = Object.freeze({
    HIGH_EXPLOSIVE: 0,
    HEAT: 1,
    THERMOBARIC: 2,
    KINETIC: 3,
    INCENDIARY: 4,
    ELECTROMAGNETIC_PULSE: 5,
    NUKE: 6,
    FART: 7
});
const fs = require('fs');
const path = require('path');
const MISSILES_FILE = path.join(__dirname, "../data/configs/missileTypes.json");
let missiles = [];
if (fs.existsSync(MISSILES_FILE)) {
    missiles = JSON.parse(fs.readFileSync(MISSILES_FILE, "utf8"));
}
function saveMissiles() {
    fs.writeFileSync(MISSILES_FILE, JSON.stringify(missiles, null, 2));
}
function addMissileType(name, range, payload, warhead, blastRadius, speed, cost) {
    let Id = 0;
    for (const missile in missiles) {
        Id++;
    }
    const msl = {
        ID: Id,
        name: name,
        range: range,
        payload: payload,
        warhead: warhead,
        blastRadius: blastRadius,
        speed: speed,
        cost: cost
    };
    missiles.push(msl);
}

function showMissiles() {
    const warheadnames = Object.keys(wahreads);
    for (const missile of missiles) {
        console.log(`${missile.name} - warhead: ${warheadnames[missile.warhead]}`);
    }
}

function getMissileType(id) {
    return missiles.find(missile => missile.ID === Number(id));
}

module.exports = { addMissileType, saveMissiles, showMissiles, getMissileType };

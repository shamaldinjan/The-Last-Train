#include "level.h"
#include "util.h"
#include "physics.h"
#include <fstream>
using namespace std;

bool isValidRoom(int floor, int room) {
    return floor >= 1 && floor <= NUM_FLOORS && room >= 1 && room <= ROOMS_PER_FLOOR;
}

const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY: return "Master Key";
        case ENT_ENERGY_PACK: return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit";
        case ENT_CLUE_4: return "Clue Digit 4";
        case ENT_FUSE: return "Fuse";
        case ENT_CAT: return "Stranded Cat";
        case ENT_CONTROL_PANEL: return "Control Panel";
        case ENT_LIFT_PASS: return "Lift Pass";
        case ENT_PASSENGER: return "Stranded Passenger";
        case ENT_MEDICAL_KIT: return "Medical Kit";
        case ENT_EMERGENCY_CARD: return "Emergency Access Card";
        case ENT_CLUE_2: return "Clue Digit 2";
        case ENT_CLUE_7: return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: return "Cabinet / Train Key";
        case ENT_CAT_CARRIER: return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token";
        default: return "Unknown";
    }
}

bool isKnownEntity(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:
        case ENT_ENERGY_PACK:
        case ENT_EMERGENCY_TOOLKIT:
        case ENT_CLUE_4:
        case ENT_FUSE:
        case ENT_CAT:
        case ENT_CONTROL_PANEL:
        case ENT_LIFT_PASS:
        case ENT_PASSENGER:
        case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD:
        case ENT_CLUE_2:
        case ENT_CLUE_7:
        case ENT_CABINET_TRAIN_KEY:
        case ENT_CAT_CARRIER:
        case ENT_OBSERVATION_TOKEN:
            return true;
        default:
            return false;
    }
}

int findEntityInRoom(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int floor, int room, int entityCount, char entitySymbol) {
    if (!isValidRoom(floor, room)) return -1;
    for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; i++) {
        if (roomEntities[floor - 1][room - 1][i] == entitySymbol) return i;
    }
    return -1;
}

bool removeEntityFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int floor, int room, int& entityCount, char entitySymbol) {
    int index = findEntityInRoom(roomEntities, floor, room, entityCount, entitySymbol);
    if (index < 0) return false;

    for (int i = index; i < entityCount - 1; i++) {
        roomEntities[floor - 1][room - 1][i] = roomEntities[floor - 1][room - 1][i + 1];
    }
    entityCount--;
    roomEntities[floor - 1][room - 1][entityCount] = ENT_NONE;
    return true;
}

static bool readRoomLabel(const char* line, int len, int pos, int& floor, int& room) {
    if (pos + 4 >= len) return false;
    if (line[pos] != 'F' || !isDigitChar(line[pos + 1]) || line[pos + 2] != '-' ||
        line[pos + 3] != 'R' || !isDigitChar(line[pos + 4])) {
        return false;
    }
    floor = line[pos + 1] - '0';
    room = line[pos + 4] - '0';
    return true;
}

bool loadBuildingMap(const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    bool floorLoaded[NUM_FLOORS];
    for (int f = 0; f < NUM_FLOORS; f++) {
        floorLoaded[f] = false;
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) horizontalConn[f][c] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = ENT_NONE;
        }
    }

    char line[MAX_LINE_LEN];
    while (readLine(file, line, MAX_LINE_LEN)) {
        int len = stringLength(line);

        int labelPos[ROOMS_PER_FLOOR];
        int labelsFound = 0;
        int floor = 0;
        bool inOrder = true;
        for (int i = 0; i < len; i++) {
            int f = 0, r = 0;
            if (readRoomLabel(line, len, i, f, r)) {
                if (labelsFound < ROOMS_PER_FLOOR) {
                    if (labelsFound == 0) floor = f;
                    if (f != floor || r != labelsFound + 1) inOrder = false;
                    labelPos[labelsFound] = i;
                }
                labelsFound++;
                i += 4;
            }
        }
        if (labelsFound != ROOMS_PER_FLOOR || !inOrder) continue;
        if (floor < 1 || floor > NUM_FLOORS) return false;
        if (floorLoaded[floor - 1]) return false;

        int cellLeft[ROOMS_PER_FLOOR];
        int cellRight[ROOMS_PER_FLOOR];

        int col = labelPos[0] - 1;
        while (col >= 0 && line[col] != '|') col--;
        cellLeft[0] = col;

        col = labelPos[ROOMS_PER_FLOOR - 1] + 5;
        while (col < len && line[col] != '|') col++;
        cellRight[ROOMS_PER_FLOOR - 1] = col;

        for (int k = 0; k < ROOMS_PER_FLOOR - 1; k++) {
            int tokenStart = -1, tokenEnd = -1;
            for (int j = labelPos[k] + 5; j < labelPos[k + 1]; j++) {
                if (line[j] != ' ') {
                    if (tokenStart < 0) tokenStart = j;
                    tokenEnd = j;
                }
            }
            if (tokenStart < 0) return false;

            char symbol = line[tokenStart];
            int tokenLen = tokenEnd - tokenStart + 1;
            if (tokenLen == 2 && symbol == 'L' && line[tokenEnd] == '1') {
                horizontalConn[floor - 1][k] = CONN_LIFT1;
            } else if (tokenLen == 1 && (symbol == CONN_DOOR || symbol == CONN_WINDOW ||
                symbol == CONN_LOCKED_DOOR || symbol == CONN_SOLID_WALL)) {
                horizontalConn[floor - 1][k] = symbol;
            } else {
                return false;
            }
            cellRight[k] = tokenStart;
            cellLeft[k + 1] = tokenEnd;
        }

        char entityLine[MAX_LINE_LEN];
        if (!readLine(file, entityLine, MAX_LINE_LEN)) return false;
        int entityLen = stringLength(entityLine);

        for (int k = 0; k < ROOMS_PER_FLOOR; k++) {
            for (int j = cellLeft[k] + 1; j < cellRight[k] && j < entityLen; j++) {
                char ch = entityLine[j];
                if (ch == ' ' || ch == '\t' || ch == '|') continue;
                if (!isKnownEntity(ch)) return false;
                if (entityCounts[floor - 1][k] >= MAX_ENTITIES_PER_ROOM) return false;
                roomEntities[floor - 1][k][entityCounts[floor - 1][k]] = ch;
                entityCounts[floor - 1][k]++;
            }
        }
        floorLoaded[floor - 1] = true;
    }

    for (int f = 0; f < NUM_FLOORS; f++) {
        if (!floorLoaded[f]) return false;
    }
    return true;
}

static bool isYes(const char* value) {
    return stringEquals(value, "YES") || stringEquals(value, "TRUE") || stringEquals(value, "1");
}

bool loadInitialState(const char* filename,
    int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = ENT_NONE;
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = false;
    emergencyTripsLeft = EMERGENCY_CARD_TRIPS;

    char line[MAX_LINE_LEN];
    char key[MAX_LINE_LEN];
    char value[MAX_LINE_LEN];

    while (readLine(file, line, MAX_LINE_LEN)) {
        int colon = 0;
        while (line[colon] != '\0' && line[colon] != ':') colon++;
        if (line[colon] != ':') continue;

        copyString(key, line, MAX_LINE_LEN);
        key[colon] = '\0';
        copyString(value, line + colon + 1, MAX_LINE_LEN);
        trimWhitespace(key);
        trimWhitespace(value);
        toUpperCase(key);
        toUpperCase(value);

        int number = 0;
        if (stringEquals(key, "START_ROOM")) {
            int f = 0, r = 0;
            if (readRoomLabel(value, stringLength(value), 0, f, r) && isValidRoom(f, r)) {
                playerFloor = f;
                playerRoom = r;
            }
        } else if (stringEquals(key, "INITIAL_ENERGY")) {
            if (!parseInt(value, number)) return false;
            energy = clampInt(number, 0, MAX_ENERGY);
        } else if (stringEquals(key, "INITIAL_TIME")) {
            if (!parseInt(value, number)) return false;
            time = clampInt(number, 0, MAX_TIME);
        } else if (stringEquals(key, "INITIAL_SCORE")) {
            if (!parseInt(value, number)) return false;
            score = (number < 0) ? 0 : number;
        } else if (stringEquals(key, "EMERGENCY_TRIPS")) {
            if (!parseInt(value, number)) return false;
            emergencyTripsLeft = (number < 0) ? 0 : number;
        } else if (stringEquals(key, "INITIAL_INVENTORY")) {
            if (!stringEquals(value, "NONE")) {
                for (int i = 0; value[i] != '\0'; i++) {
                    if (isKnownEntity(value[i])) addItem(inventory, inventoryCount, value[i]);
                }
            }
        } else if (stringEquals(key, "CLUES_COLLECTED")) {
            for (int i = 0; value[i] != '\0'; i++) {
                if (value[i] == ENT_CLUE_4) objectives[OBJ_CLUE_4] = true;
                if (value[i] == ENT_CLUE_2) objectives[OBJ_CLUE_2] = true;
                if (value[i] == ENT_CLUE_7) objectives[OBJ_CLUE_7] = true;
            }
        } else if (stringEquals(key, "PASSENGER_RESCUED")) {
            objectives[OBJ_PASSENGER_RESCUED] = isYes(value);
        } else if (stringEquals(key, "CAT_RESCUED")) {
            objectives[OBJ_CAT_SECURED] = isYes(value);
        } else if (stringEquals(key, "CABINET_UNLOCKED")) {
            objectives[OBJ_CABINET_UNLOCKED] = isYes(value);
        } else if (stringEquals(key, "TRAIN_KEY_COLLECTED")) {
            objectives[OBJ_TRAIN_KEY] = isYes(value);
        } else if (stringEquals(key, "FUSE_INSTALLED")) {
            objectives[OBJ_FUSE_INSTALLED] = isYes(value);
        } else if (stringEquals(key, "LIFT_PASS_COLLECTED")) {
            objectives[OBJ_LIFT_PASS] = isYes(value);
        } else if (stringEquals(key, "TRAIN_PREPARED")) {
            objectives[OBJ_TRAIN_PREPARED] = isYes(value);
        }
    }

    if (objectives[OBJ_TRAIN_KEY]) objectives[OBJ_CABINET_UNLOCKED] = true;
    if (objectives[OBJ_FUSE_INSTALLED]) objectives[OBJ_FUSE_COLLECTED] = true;
    if (objectives[OBJ_CAT_SECURED]) objectives[OBJ_CAT_CARRIER] = true;
    if (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS]) objectives[OBJ_LIFT2_ACTIVE] = true;
    if (hasItem(inventory, inventoryCount, ENT_MASTER_KEY)) objectives[OBJ_MASTER_KEY] = true;
    if (hasItem(inventory, inventoryCount, ENT_FUSE)) objectives[OBJ_FUSE_COLLECTED] = true;
    if (hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) objectives[OBJ_CAT_CARRIER] = true;
    if (objectives[OBJ_LIFT_PASS] && !hasItem(inventory, inventoryCount, ENT_LIFT_PASS)) {
        addItem(inventory, inventoryCount, ENT_LIFT_PASS);
    }
    if (objectives[OBJ_TRAIN_KEY] && !objectives[OBJ_TRAIN_PREPARED] &&
        !hasItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY)) {
        addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
    }
    return true;
}

void syncEntitiesWithObjectives(bool objectives[NUM_OBJECTIVES],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            int& count = entityCounts[f - 1][r - 1];
            if (objectives[OBJ_MASTER_KEY]) removeEntityFromRoom(roomEntities, f, r, count, ENT_MASTER_KEY);
            if (objectives[OBJ_FUSE_COLLECTED]) removeEntityFromRoom(roomEntities, f, r, count, ENT_FUSE);
            if (objectives[OBJ_LIFT_PASS]) removeEntityFromRoom(roomEntities, f, r, count, ENT_LIFT_PASS);
            if (objectives[OBJ_TRAIN_KEY]) removeEntityFromRoom(roomEntities, f, r, count, ENT_CABINET_TRAIN_KEY);
            if (objectives[OBJ_CAT_CARRIER]) removeEntityFromRoom(roomEntities, f, r, count, ENT_CAT_CARRIER);
            if (objectives[OBJ_PASSENGER_RESCUED]) removeEntityFromRoom(roomEntities, f, r, count, ENT_PASSENGER);
            if (objectives[OBJ_CAT_SECURED]) removeEntityFromRoom(roomEntities, f, r, count, ENT_CAT);
        }
    }
}

bool validateStartingRoom(int startFloor, int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (!isValidRoom(startFloor, startRoom)) return false;

    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char connType = CONN_NONE;
            if (isDirectlyConnected(startFloor, startRoom, f, r, horizontalConn, connType)) return true;
        }
    }
    return false;
}

#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

bool handleMoveCommand(int targetFloor, int targetRoom,
    int& currentFloor, int& currentRoom,
    int& energy, int& time,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
    int& emergencyTripsLeft, bool lift2Operational) {
    if (!isValidRoom(targetFloor, targetRoom)) {
        cout << "There is no such room. Floors are 1-" << NUM_FLOORS
            << " and rooms are 1-" << ROOMS_PER_FLOOR<<endl;
        return false;
    }
    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        cout << "You are already in F" << currentFloor << "-R" << currentRoom << endl;
        return false;
    }

    char connType = CONN_NONE;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType)) {
        if (connType == CONN_SOLID_WALL) {
            cout << "A solid wall stands between you and F" << targetFloor << "-R" << targetRoom<<endl;
        } else {
            cout << "F" << targetFloor << "-R" << targetRoom
                << " cannot be reached in one move from here. Type 'look' to see the ways out."<<endl;
        }
        return false;
    }

    bool sameFloor = (targetFloor == currentFloor);
    bool usesLift2 = (connType == CONN_LIFT2);

    if (usesLift2 && !canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)) {
        cout << "Lift 2 is offline. Install the Fuse in the Control Panel and collect the Lift Pass"
            << " (or find an Emergency Access Card)."<<endl;
        return false;
    }
    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount,
        emergencyTripsLeft, lift2Operational)) {
        if (connType == CONN_LOCKED_DOOR) {
            cout << "The door is locked. You need the Master Key."<<endl;
        } else if (usesLift2) {
            cout << "Lift 2 is offline and you have no Emergency Access Card to override it."<<endl;
        } else {
            cout << "You cannot go that way."<<endl;
        }
        return false;
    }

    int deltaEnergy = 0, deltaTime = 0;
    getMoveCost(connType, sameFloor, deltaEnergy, deltaTime);
    applyResourceDelta(energy, time, deltaEnergy, deltaTime);

    if (usesLift2 && !lift2Operational) {
        emergencyTripsLeft--;
        cout << "The Emergency Access Card overrides Lift 2 ("
            << emergencyTripsLeft << " emergency trip(s) left)."<<endl;
    }
    if (connType == CONN_LOCKED_DOOR) cout << "The Master Key opens the locked door."<<endl;

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You go to F" << currentFloor << "-R" << currentRoom << " by "
        << getConnectionName(connType, sameFloor) << " ("
        << deltaEnergy << " energy, " << deltaTime << " time)."<<endl;
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
    int& energy, int& time,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount,
    bool objectives[NUM_OBJECTIVES], int& score) {
    if (!isValidRoom(currentFloor, currentRoom)) return false;

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << "You search the room carefully (" << COST_INSPECT_ENERGY << " energy, "
        << COST_INSPECT_TIME << " time).\n";
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; i++) {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][i];

        int clueObjective = -1;
        if (symbol == ENT_CLUE_4) clueObjective = OBJ_CLUE_4;
        if (symbol == ENT_CLUE_2) clueObjective = OBJ_CLUE_2;
        if (symbol == ENT_CLUE_7) clueObjective = OBJ_CLUE_7;

        if (clueObjective >= 0) {
            int position = 0;
            for (int p = 0; p < CABINET_CODE_LEN; p++) {
                if (CABINET_CODE[p] == symbol) position = p + 1;
            }
            if (!objectives[clueObjective]) {
                objectives[clueObjective] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                cout << "  Clue found! Digit " << symbol << " is scratched into the wall, marked \"no. "
                    << position << " of " << CABINET_CODE_LEN << "\". (+" << SCORE_CLUE_FOUND << " score)" << endl;
            } else {
                cout << "  You already noted this clue: digit " << symbol << ", no. " << position << "." << endl;
            }
        } else if (symbol == ENT_PASSENGER) {
            cout << "  The passenger is hurt and cannot walk. A Medical Kit (%) used here would help." << endl;
        } else if (symbol == ENT_CAT) {
            cout << "  The cat will not come to you. A Cat Carrier (@) used here would secure it."<<endl;
        } else if (symbol == ENT_CONTROL_PANEL) {
            if (objectives[OBJ_FUSE_INSTALLED]) {
                cout << "  The Control Panel is powered."<<endl;
            } else {
                cout << "  The Control Panel is dead: its fuse slot is empty. Use a Fuse (*) here."<<endl;
            }
        } else if (symbol == ENT_CABINET_TRAIN_KEY) {
            if (objectives[OBJ_CABINET_UNLOCKED]) {
                cout << "  The cabinet is open. The Train Key (^) can be collected."<<endl;
            } else {
                cout << "  A locked cabinet with a " << CABINET_CODE_LEN
                    << "-digit keypad. Type: unlock <code>"<<endl;
            }
        }
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
    int& energy, int& time, int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES]) {
    if (findEntityInRoom(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol) < 0) {
        cout << "There is no " << getEntityName(itemSymbol) << " in this room."<<endl;
        return false;
    }

    if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
        cout << "A clue cannot be carried. Type 'inspect' to read and note it."<<endl;
        return false;
    }
    if (itemSymbol == ENT_PASSENGER) {
        cout << "The passenger needs treatment first: use a Medical Kit here."<<endl;
        return false;
    }
    if (itemSymbol == ENT_CAT) {
        cout << "The cat slips away from your hands. Use a Cat Carrier here."<<endl;
        return false;
    }
    if (itemSymbol == ENT_CONTROL_PANEL) {
        cout << "The Control Panel is bolted to the wall."<<endl;
        return false;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The Train Key is inside a locked cabinet. Type: unlock <code>"<<endl;
        return false;
    }
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your bag is full (" << MAX_INVENTORY_CAPACITY << " items)."<<endl;
        return false;
    }

    removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol);
    addItem(inventory, inventoryCount, itemSymbol);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    const char* name = (itemSymbol == ENT_CABINET_TRAIN_KEY) ? "Train Key" : getEntityName(itemSymbol);
    cout << "You collect the " << name << " (" << COST_ITEM_PICKUP_ENERGY << " energy, "
        << COST_ITEM_PICKUP_TIME << " time)."<<endl;

    if (itemSymbol == ENT_MASTER_KEY) {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
        cout << "  It opens locked doors automatically. (+" << SCORE_KEY_COLLECT << " score)"<<endl;
    } else if (itemSymbol == ENT_FUSE) {
        objectives[OBJ_FUSE_COLLECTED] = true;
        cout << "  It belongs in the Control Panel." <<endl;
    } else if (itemSymbol == ENT_LIFT_PASS) {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
        cout << "  (+" << SCORE_LIFT_PASS << " score)" << endl;
        if (objectives[OBJ_FUSE_INSTALLED]) {
            objectives[OBJ_LIFT2_ACTIVE] = true;
            cout << "  Lift 2 is now operational!" << endl;
        } else {
            cout << "  Lift 2 still has no power: the Control Panel needs a Fuse." << endl;
        }
    } else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
        cout << "  Use it at the Train Platform (F" << TRAIN_PLATFORM_FLOOR << "-R" << TRAIN_PLATFORM_ROOM
            << ") to prepare the train. (+" << SCORE_TRAIN_KEY << " score)" << endl;
    } else if (itemSymbol == ENT_CAT_CARRIER) {
        objectives[OBJ_CAT_CARRIER] = true;
    } else if (itemSymbol == ENT_EMERGENCY_CARD) {
        cout << "  It can override Lift 2 while the lift is offline." << endl;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES]) {
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        cout << "You are not carrying the " << getEntityName(itemSymbol) << "."<<endl;
        return false;
    }

    switch (itemSymbol) {
        case ENT_ENERGY_PACK:
            removeItem(inventory, inventoryCount, itemSymbol);
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            cout << "You use the Energy Pack: +" << BONUS_ENERGY_PACK << " energy." << endl;
            return true;

        case ENT_EMERGENCY_TOOLKIT:
            removeItem(inventory, inventoryCount, itemSymbol);
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, BONUS_EMERGENCY_TOOLKIT);
            cout << "You use the Emergency Toolkit: +" << BONUS_EMERGENCY_TOOLKIT << " energy and +"
                << BONUS_EMERGENCY_TOOLKIT << " time." << endl;
            return true;

        case ENT_OBSERVATION_TOKEN:
            removeItem(inventory, inventoryCount, itemSymbol);
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            cout << "You use the Observation Token: +" << BONUS_OBSERVATION_TOKEN << " time."<<endl;
            return true;

        case ENT_FUSE:
            if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            cout << "The Control Panel already has a fuse."<<endl;
            return false;
        }
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            cout << "You install the Fuse. The Control Panel hums back to life. (+"
                << SCORE_INSTALL_FUSE << " score)"<<endl;
            if (objectives[OBJ_LIFT2_ACTIVE]) cout << "  Lift 2 is now operational!"<<endl;
            else cout << "  Lift 2 has power, but it will not run without the Lift Pass." <<endl;
            return true;

        case ENT_MEDICAL_KIT:
            if (objectives[OBJ_PASSENGER_RESCUED]) {
            cout << "The passenger has already been treated." << endl;
            return false;
        }
            removeItem(inventory, inventoryCount, itemSymbol);
            objectives[OBJ_PASSENGER_RESCUED] = true;
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            cout << "You treat the passenger with the Medical Kit. They can walk again and will follow you. (+"
                << SCORE_RESCUE_PASSENGER << " score)" << endl;
            return true;

        case ENT_CAT_CARRIER:
            if (objectives[OBJ_CAT_SECURED]) {
            cout << "The cat is already safe in the carrier." << endl;
            return false;
        }
            objectives[OBJ_CAT_SECURED] = true;
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_SECURE_CAT);
            cout << "The cat climbs into the carrier. You carry it with you. (+"
                << SCORE_SECURE_CAT << " score)" << endl;
            return true;

        case ENT_CABINET_TRAIN_KEY:
            if (currentFloor != TRAIN_PLATFORM_FLOOR || currentRoom != TRAIN_PLATFORM_ROOM) {
            cout << "The Train Key only fits the train. Take it to the Train Platform (F"
                << TRAIN_PLATFORM_FLOOR << "-R" << TRAIN_PLATFORM_ROOM << ")"<<endl;
            return false;
        }
            removeItem(inventory, inventoryCount, itemSymbol);
            objectives[OBJ_TRAIN_PREPARED] = true;
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
            cout << "You turn the Train Key. The engine starts: the train is prepared. (+"
                << SCORE_PREPARE_TRAIN << " score)" << endl;
            return true;

        case ENT_MASTER_KEY:
            cout << "The Master Key works by itself whenever you go through a locked door." << endl;
            return false;

        case ENT_LIFT_PASS:
        case ENT_EMERGENCY_CARD:
            cout << "Just carry it: it is checked automatically when you take Lift 2." << endl;
            return false;

        default:
            cout << "You cannot use that." << endl;
            return false;
    }
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
    bool objectives[NUM_OBJECTIVES], int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount) {
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already unlocked." << endl;
        return false;
    }
    if (findEntityInRoom(roomEntities, currentFloor, currentRoom, entityCount, ENT_CABINET_TRAIN_KEY) < 0) {
        cout << "There is no cabinet in this room." << endl;
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        cout << "The keypad wants " << CABINET_CODE_LEN
            << " digits and you have not found all the clues yet. Inspect rooms to find them."<<endl;
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) {
        cout << "The keypad flashes red. Wrong code."<<endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << "The keypad turns green and the cabinet swings open. (+" << SCORE_CABINET_UNLOCK
        << " score)  The Train Key (^) is inside: collect it."<<endl;
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED]) return true;
    return energy <= 0 || time <= 0;
}

static const int MAX_TOKENS = 4;

static const int NUM_ITEM_ALIASES = 23;
static const char* const ITEM_ALIAS_NAMES[NUM_ITEM_ALIASES] = {
    "KEY", "MASTERKEY", "PACK", "ENERGYPACK", "TOOLKIT", "EMERGENCYTOOLKIT", "FUSE",
    "PASS", "LIFTPASS", "MEDKIT", "MEDICALKIT", "CARD", "ACCESSCARD", "EMERGENCYCARD",
    "TRAINKEY", "CABINET", "CARRIER", "CATCARRIER", "TOKEN", "OBSERVATIONTOKEN",
    "CAT", "PASSENGER", "PANEL"
    };
static const char ITEM_ALIAS_SYMBOLS[NUM_ITEM_ALIASES] = {
    ENT_MASTER_KEY, ENT_MASTER_KEY, ENT_ENERGY_PACK, ENT_ENERGY_PACK, ENT_EMERGENCY_TOOLKIT,
    ENT_EMERGENCY_TOOLKIT, ENT_FUSE, ENT_LIFT_PASS, ENT_LIFT_PASS, ENT_MEDICAL_KIT, ENT_MEDICAL_KIT,
    ENT_EMERGENCY_CARD, ENT_EMERGENCY_CARD, ENT_EMERGENCY_CARD, ENT_CABINET_TRAIN_KEY,
    ENT_CABINET_TRAIN_KEY, ENT_CAT_CARRIER, ENT_CAT_CARRIER, ENT_OBSERVATION_TOKEN,
    ENT_OBSERVATION_TOKEN, ENT_CAT, ENT_PASSENGER, ENT_CONTROL_PANEL
    };

static int splitTokens(const char* line, char tokens[MAX_TOKENS][MAX_NAME_LEN]) {
    int count = 0;
    int i = 0;
    while (line[i] != '\0' && count < MAX_TOKENS) {
        while (isSpaceChar(line[i])) i++;
        if (line[i] == '\0') break;

        int len = 0;
        while (line[i] != '\0' && !isSpaceChar(line[i])) {
            if (len < MAX_NAME_LEN - 1) tokens[count][len++] = line[i];
            i++;
        }
        tokens[count][len] = '\0';
        count++;
    }
    return count;
}

static char resolveItemSymbol(char tokens[MAX_TOKENS][MAX_NAME_LEN], int tokenCount) {
    if (tokenCount < 2) return ENT_NONE;
    if (tokenCount == 2 && tokens[1][1] == '\0' && isKnownEntity(tokens[1][0])) return tokens[1][0];

    char joined[MAX_LINE_LEN];
    joined[0] = '\0';
    for (int t = 1; t < tokenCount; t++) {
        int used = stringLength(joined);
        copyString(joined + used, tokens[t], MAX_LINE_LEN - used);
    }
    toUpperCase(joined);

    for (int i = 0; i < NUM_ITEM_ALIASES; i++) {
        if (stringEquals(joined, ITEM_ALIAS_NAMES[i])) return ITEM_ALIAS_SYMBOLS[i];
    }
    return ENT_NONE;
}

static bool parseRoomSpec(char tokens[MAX_TOKENS][MAX_NAME_LEN], int tokenCount, int first,
    int& floor, int& room) {
    if (tokenCount >= first + 2) {
        return parseInt(tokens[first], floor) && parseInt(tokens[first + 1], room);
    }
    if (tokenCount == first + 1) {
        char text[MAX_NAME_LEN];
        copyString(text, tokens[first], MAX_NAME_LEN);
        toUpperCase(text);

        int i = 0;
        if (text[i] == 'F') i++;
        if (!isDigitChar(text[i])) return false;
        floor = text[i] - '0';
        i++;
        if (text[i] != '-') return false;
        i++;
        if (text[i] == 'R') i++;
        if (!isDigitChar(text[i]) || text[i + 1] != '\0') return false;
        room = text[i] - '0';
        return true;
    }
    return false;
}

static void showCurrentRoom(int floor, int room,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],
    const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
    int emergencyTripsLeft, bool lift2Operational) {
    renderRoomDetails(floor, room, roomEntities, entityCounts[floor - 1][room - 1]);
    renderExits(floor, room, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
}

static void listRemainingEntities(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    cout << "Still in the building right now:\n";
    int shown = 0;
    for (int f = NUM_FLOORS; f >= 1; f--) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            for (int e = 0; e < entityCounts[f - 1][r - 1]; e++) {
                char symbol = roomEntities[f - 1][r - 1][e];
                cout << "  F" << f << "-R" << r << "  [" << symbol << "] " << getEntityName(symbol) << '\n';
                shown++;
            }
        }
    }
    if (shown == 0) cout << "  Nothing.\n";
}

static bool useTargetPresent(char itemSymbol, int floor, int room,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount, const bool objectives[NUM_OBJECTIVES]) {
    if (itemSymbol == ENT_FUSE &&
        findEntityInRoom(roomEntities, floor, room, entityCount, ENT_CONTROL_PANEL) < 0) {
        cout << "The Fuse has to go into the Control Panel, and there is none in this room." << endl;
        return false;
    }
    if (itemSymbol == ENT_MEDICAL_KIT && !objectives[OBJ_PASSENGER_RESCUED] &&
        findEntityInRoom(roomEntities, floor, room, entityCount, ENT_PASSENGER) < 0) {
        cout << "Save the Medical Kit for the stranded passenger. They are not in this room." << endl;
        return false;
    }
    if (itemSymbol == ENT_CAT_CARRIER && !objectives[OBJ_CAT_SECURED] &&
        findEntityInRoom(roomEntities, floor, room, entityCount, ENT_CAT) < 0) {
        cout << "The Cat Carrier is for the stranded cat. It is not in this room."<<endl;
        return false;
    }
    return true;
}

static void updateMissionStatus(int floor, int room, int energy, int time,
    bool objectives[NUM_OBJECTIVES], int& score) {
    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED]) return;

    bool atTrain = (floor == TRAIN_PLATFORM_FLOOR && room == TRAIN_PLATFORM_ROOM);
    if (atTrain && objectives[OBJ_TRAIN_PREPARED] &&
        objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED]) {
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
    } else if (energy <= 0 || time <= 0) {
        objectives[OBJ_MISSION_FAILED] = true;
    }
}

static void printBriefing() {
    printHeader("THE LAST TRAIN");
    cout << "The station building is closing down and the last train leaves soon." << endl;
    cout << "A passenger and a cat are still stranded inside." << endl;
    cout << "To win you must, before your energy or time runs out:" << endl;
    cout << "  1. rescue the passenger   (they need a Medical Kit)" << endl;
    cout << "  2. secure the cat         (it needs a Cat Carrier)" << endl;
    cout << "  3. prepare the train      (use the Train Key at the platform, F"
        << TRAIN_PLATFORM_FLOOR << "-R" << TRAIN_PLATFORM_ROOM << ")"<<endl;
    cout << "  4. be on the Train Platform with all of that done" << endl<<endl;
    cout << "The Train Key is locked in a cabinet: find the three clue digits to open it." << endl;
    cout << "Every move and action costs energy and time. Type 'help' for the commands." << endl;
}

static bool chooseStartingRoom(int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char line[MAX_LINE_LEN];
    char tokens[MAX_TOKENS][MAX_NAME_LEN];

    renderAsciiBuilding(0, 0);
    cout << '\n';

    while (true) {
        cout << "Choose your starting room as <floor> <room> (for example: 1 2)," << endl
            << "or type 'load' to continue a saved game, or 'quit'." << endl << "start> ";
        if (!readLine(cin, line, MAX_LINE_LEN)) return false;

        int tokenCount = splitTokens(line, tokens);
        if (tokenCount == 0) continue;

        char command[MAX_NAME_LEN];
        copyString(command, tokens[0], MAX_NAME_LEN);
        toUpperCase(command);

        if (stringEquals(command, "QUIT") || stringEquals(command, "EXIT") || stringEquals(command, "Q")) {
            return false;
        }
        if (stringEquals(command, "LOAD")) {
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                roomEntities, entityCounts)) {
                cout << "Saved game loaded from " << SAVE_FILE << "."<<endl;
                return true;
            }
            cout << "No usable saved game was found at " << SAVE_FILE << "."<<endl;
            continue;
        }

        int floor = 0, room = 0;
        if (!parseRoomSpec(tokens, tokenCount, 0, floor, room)) {
            cout << "Please type two numbers, the floor and then the room."<<endl;
            continue;
        }
        if (!validateStartingRoom(floor, room, horizontalConn)) {
            cout << "That is not a valid starting room. Floors are 1-" << NUM_FLOORS
                << " and rooms are 1-" << ROOMS_PER_FLOOR << "."<<endl;
            continue;
        }
        playerFloor = floor;
        playerRoom = room;
        cout << "You start in F" << playerFloor << "-R" << playerRoom << "."<<endl;
        return true;
    }
}

void runSimulation(int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char line[MAX_LINE_LEN];
    char tokens[MAX_TOKENS][MAX_NAME_LEN];
    char command[MAX_NAME_LEN];
    bool quitRequested = false;

    syncEntitiesWithObjectives(objectives, roomEntities, entityCounts);

    clearScreen();
    printBriefing();

    if (!validateStartingRoom(playerFloor, playerRoom, horizontalConn)) {
        if (!chooseStartingRoom(playerFloor, playerRoom, energy, time, score,
            inventory, inventoryCount, objectives, emergencyTripsLeft,
            horizontalConn, roomEntities, entityCounts)) {
            cout << "Goodbye."<<endl;
            return;
        }
    }

    cout << '\n';
    showCurrentRoom(playerFloor, playerRoom, horizontalConn, roomEntities, entityCounts,
        inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);

    while (!quitRequested) {
        updateMissionStatus(playerFloor, playerRoom, energy, time, objectives, score);
        if (checkEndConditions(energy, time, objectives)) break;

        cout << '\n';
        renderDashboard(playerFloor, playerRoom, energy, time, score,
            inventory, inventoryCount, emergencyTripsLeft);
        cout << "> ";
        if (!readLine(cin, line, MAX_LINE_LEN)) {
            quitRequested = true;
            break;
        }

        int tokenCount = splitTokens(line, tokens);
        if (tokenCount == 0) continue;
        copyString(command, tokens[0], MAX_NAME_LEN);
        toUpperCase(command);

        int& roomEntityCount = entityCounts[playerFloor - 1][playerRoom - 1];
        bool lift2Operational = objectives[OBJ_LIFT2_ACTIVE];
        bool moved = false;

        if (stringEquals(command, "MOVE") || stringEquals(command, "GO") || stringEquals(command, "M")) {
            int floor = 0, room = 0;
            if (!parseRoomSpec(tokens, tokenCount, 1, floor, room)) {
                cout << "Move where? Type: move <floor> <room>   (for example: move 2 1)"<<endl;
            } else {
                moved = handleMoveCommand(floor, room, playerFloor, playerRoom, energy, time,
                    horizontalConn, inventory, inventoryCount,
                    emergencyTripsLeft, lift2Operational);
            }
        } else if (stringEquals(command, "LEFT") || stringEquals(command, "L") ||
            stringEquals(command, "RIGHT") || stringEquals(command, "R")) {
            int step = (command[0] == 'L') ? -1 : 1;
            if (!isValidRoom(playerFloor, playerRoom + step)) {
                cout << "You are at the end of the floor: there is no room on that side."<<endl;
            } else {
                moved = handleMoveCommand(playerFloor, playerRoom + step, playerFloor, playerRoom,
                    energy, time, horizontalConn, inventory, inventoryCount,
                    emergencyTripsLeft, lift2Operational);
            }
        } else if (stringEquals(command, "UP") || stringEquals(command, "U") ||
            stringEquals(command, "DOWN") || stringEquals(command, "D")) {
            int step = (command[0] == 'U') ? 1 : -1;
            int targetFloor = 0;
            for (int f = playerFloor + step; f >= 1 && f <= NUM_FLOORS && targetFloor == 0; f += step) {
                char connType = CONN_NONE;
                if (isDirectlyConnected(playerFloor, playerRoom, f, playerRoom, horizontalConn, connType)) {
                    targetFloor = f;
                }
            }
            if (targetFloor == 0) {
                cout << "There are no stairs or lift going " << (step > 0 ? "up" : "down")
                    << " from this room."<<endl;
            } else {
                moved = handleMoveCommand(targetFloor, playerRoom, playerFloor, playerRoom,
                    energy, time, horizontalConn, inventory, inventoryCount,
                    emergencyTripsLeft, lift2Operational);
            }
        } else if (stringEquals(command, "LOOK") || stringEquals(command, "EXITS")) {
            showCurrentRoom(playerFloor, playerRoom, horizontalConn, roomEntities, entityCounts,
                inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
        } else if (stringEquals(command, "INSPECT") || stringEquals(command, "I") ||
            stringEquals(command, "SEARCH") || stringEquals(command, "EXAMINE")) {
            handleInspectCommand(playerFloor, playerRoom, energy, time,
                roomEntities, roomEntityCount, objectives, score);
        } else if (stringEquals(command, "COLLECT") || stringEquals(command, "TAKE") ||
            stringEquals(command, "GET") || stringEquals(command, "PICK") ||
            stringEquals(command, "C")) {
            char symbol = resolveItemSymbol(tokens, tokenCount);
            if (symbol == ENT_NONE) {
                cout << "Collect what? Type the item's symbol or name, e.g. collect <   or   collect key"<<endl;
            } else {
                handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score,
                    roomEntities, roomEntityCount, inventory, inventoryCount, objectives);
            }
        } else if (stringEquals(command, "USE")) {
            char symbol = resolveItemSymbol(tokens, tokenCount);
            if (symbol == ENT_NONE) {
                cout << "Use what? Type the item's symbol or name, e.g. use )   or   use pack"<<endl;
            } else if (!hasItem(inventory, inventoryCount, symbol)) {
                cout << "You are not carrying the " << getEntityName(symbol) << "."<<endl;
            } else if (useTargetPresent(symbol, playerFloor, playerRoom, roomEntities,
                roomEntityCount, objectives)) {
                bool passengerBefore = objectives[OBJ_PASSENGER_RESCUED];
                bool catBefore = objectives[OBJ_CAT_SECURED];
                if (handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, objectives)) {
                    if (!passengerBefore && objectives[OBJ_PASSENGER_RESCUED]) {
                        removeEntityFromRoom(roomEntities, playerFloor, playerRoom, roomEntityCount, ENT_PASSENGER);
                    }
                    if (!catBefore && objectives[OBJ_CAT_SECURED]) {
                        removeEntityFromRoom(roomEntities, playerFloor, playerRoom, roomEntityCount, ENT_CAT);
                    }
                }
            }
        } else if (stringEquals(command, "UNLOCK")) {
            if (tokenCount < 2) {
                cout << "Type the code after the command, e.g. unlock 123"<<endl;
            } else {
                handleUnlockCabinetCommand(tokens[1], playerFloor, playerRoom, objectives, score,
                    roomEntities, roomEntityCount);
            }
        } else if (stringEquals(command, "MAP")) {
            renderAsciiBuilding(playerFloor, playerRoom);
            listRemainingEntities(roomEntities, entityCounts);
        } else if (stringEquals(command, "STATUS") || stringEquals(command, "OBJECTIVES") ||
            stringEquals(command, "O")) {
            renderObjectivesChecklist(objectives);
        } else if (stringEquals(command, "SAVE")) {
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                roomEntities, entityCounts)) {
                cout << "Game saved to " << SAVE_FILE << "."<<endl;
            } else {
                cout << "The game could not be saved to " << SAVE_FILE << "."<<endl;
            }
        } else if (stringEquals(command, "LOAD")) {
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                inventory, inventoryCount, objectives, emergencyTripsLeft,
                roomEntities, entityCounts)) {
                cout << "Saved game loaded from " << SAVE_FILE << "."<<endl;
                moved = true;
            } else {
                cout << "No usable saved game was found at " << SAVE_FILE << ". Nothing changed."<<endl;
            }
        } else if (stringEquals(command, "HELP") || stringEquals(command, "H") || stringEquals(command, "?")) {
            renderHelp();
        } else if (stringEquals(command, "QUIT") || stringEquals(command, "EXIT") || stringEquals(command, "Q")) {
            quitRequested = true;
        } else {
            cout << "Unknown command '" << tokens[0] << "'. Type 'help' to see the commands."<<endl;
        }

        if (moved) {
            showCurrentRoom(playerFloor, playerRoom, horizontalConn, roomEntities, entityCounts,
                inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
        }
    }

    bool victory = objectives[OBJ_MISSION_WON];
    cout << '\n';
    if (victory) {
        printHeader("MISSION ACCOMPLISHED");
        cout << "The passenger and the cat are on board, and the last train pulls out on time." << endl;
        cout << "(+" << SCORE_MISSION_VICTORY << " score for the victory)" << endl;
    } else if (objectives[OBJ_MISSION_FAILED]) {
        printHeader("MISSION FAILED");
        if (energy <= 0) cout << "You are out of energy and cannot go on." << endl;
        if (time <= 0) cout << "Time is up: the last train has left without you." << endl;
    } else {
        printHeader("GAME ENDED");
        cout << "You left before the mission was finished." << endl;
    }

    cout << "\nFinal score: " << score << "    Energy left: " << energy
        << "    Time left: " << time <<endl;
    renderObjectivesChecklist(objectives);

    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
    cout << "\nA summary of this game was written to " << SUMMARY_FILE <<endl;
}

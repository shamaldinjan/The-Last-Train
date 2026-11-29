#include<iostream>
#include "viewer_iface.h"
#include "physics.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <fstream>
using namespace std;
// Terminal UI and dashboard rendering using primitive parameters

static void printRule() {
    for (int i = 0; i < 60; i++) std::cout << '-';
    cout << '\n';
}

// Draws a meter such as [########------------] for value out of maxValue.
static void printBar(int value, int maxValue, int width) {
    int filled = (maxValue > 0) ? (value * width) / maxValue : 0;
    filled = clampInt(filled, 0, width);
    if (value > 0 && filled == 0) filled = 1;        // never show an empty bar while some is left

    cout << '[';
    for (int i = 0; i < width; i++) std::cout << (i < filled ? '#' : '-');
    cout << ']';
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    const int BAR_WIDTH = 20;

    printRule();
    cout << " Location: F" << playerFloor << "-R" << playerRoom;
    if (playerFloor == TRAIN_PLATFORM_FLOOR && playerRoom == TRAIN_PLATFORM_ROOM) {
    cout << " (Train Platform)";
    }
    cout << "     Score: " << score << '\n';

    cout << " Energy ";
    printBar(energy, MAX_ENERGY, BAR_WIDTH);
    cout << ' ' << energy << '/' << MAX_ENERGY << '\n';

    cout << " Time   ";
    printBar(time, MAX_TIME, BAR_WIDTH);
    cout << ' ' << time << '/' << MAX_TIME << '\n';

    cout << " Bag (" << inventoryCount << '/' << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount == 0) std::cout << "empty";
    for (int i = 0; i < inventoryCount; i++) {
        if (i > 0) std::cout << ", ";
        cout << '[' << inventory[i] << "] " << getEntityName(inventory[i]);
    }
    cout << '\n';

    if (hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD)) {
        std::cout << " Emergency Lift 2 trips left: " << emergencyTripsLeft << '\n';
    }
    printRule();
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    std::cout << "Room F" << floor << "-R" << room;
    if (floor == TRAIN_PLATFORM_FLOOR && room == TRAIN_PLATFORM_ROOM) {
        std::cout << " - the Train Platform. The last train is waiting here";
    }
    cout << '\n';

    if (!isValidRoom(floor, room) || entityCount <= 0) {
        std::cout << "  Nothing of interest here."<<endl;
        return;
    }
    for (int i = 0; i < entityCount && i < MAX_ENTITIES_PER_ROOM; i++) {
        char symbol = roomEntities[floor - 1][room - 1][i];
        std::cout << "  [" << symbol << "] " << getEntityName(symbol) << '\n';
    }
}

void renderExits(int floor, int room,
                 const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    cout << "Ways out:"<<endl;
    int shown = 0;

    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char connType = CONN_NONE;
            if (!isDirectlyConnected(floor, room, f, r, horizontalConn, connType)) continue;

            int deltaEnergy = 0, deltaTime = 0;
            getMoveCost(connType, f == floor, deltaEnergy, deltaTime);

            std::cout << "  F" << f << "-R" << r << "  " << getConnectionName(connType, f == floor)
                      << "  (" << deltaEnergy << " energy, " << deltaTime << " time)";

            if (!canTraverse(f, r, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
                if (connType == CONN_LOCKED_DOOR) std::cout << "  LOCKED: needs the Master Key";
                if (connType == CONN_LIFT2) std::cout << "  OFFLINE: needs Fuse installed + Lift Pass, or an Emergency Access Card";
            } else if (connType == CONN_LIFT2 && !lift2Operational) {
                std::cout << "  emergency trip (" << emergencyTripsLeft << " left)";
            }
            std::cout << '\n';
            shown++;
        }
    }
    if (shown == 0) std::cout << "  None."<<endl;
}

// Prints the blueprint from building.txt with the player's room wrapped in [ ].
// The blueprint is the original plan, so it shows where objects started.
void renderAsciiBuilding(int playerFloor, int playerRoom) {
    std::ifstream file(BUILDING_MAP_FILE);
    if (!file.is_open()) {
        std::cout << "(The building blueprint " << BUILDING_MAP_FILE << " could not be opened.)"<<endl;
        return;
    }

    char line[MAX_LINE_LEN];
    bool diagramStarted = false;

    while (readLine(file, line, MAX_LINE_LEN)) {
        int len = stringLength(line);

        bool blank = true;
        for (int i = 0; i < len; i++) {
            if (!isSpaceChar(line[i])) blank = false;
        }
        if (blank) {
            if (diagramStarted) break;               // the legend below the diagram is printed by us
            continue;
        }
        diagramStarted = true;

        for (int i = 1; i + 5 < len; i++) {
            if (line[i] == 'F' && line[i + 1] == (char)('0' + playerFloor) && line[i + 2] == '-' &&
                line[i + 3] == 'R' && line[i + 4] == (char)('0' + playerRoom) &&
                line[i - 1] == ' ' && line[i + 5] == ' ') {
                line[i - 1] = '[';
                line[i + 5] = ']';
                break;
            }
        }
        cout << line << '\n';
    }

    cout << '\n';
    if (isValidRoom(playerFloor, playerRoom)) {
    cout << "[F" << playerFloor << "-R" << playerRoom << "] = you are here      ";
    }
    cout << "Train Platform = F" << TRAIN_PLATFORM_FLOOR << "-R" << TRAIN_PLATFORM_ROOM << '\n';
    cout << "D door   W window   L locked door   # wall   L1 Lift 1   L2 Lift 2   S stairs"<<endl;
    cout << "< Master Key   ) Energy Pack   \\ Toolkit   * Fuse   ( Lift Pass   % Medical Kit"<<endl;
    cout << "$ Access Card  @ Cat Carrier   & Token     ^ Cabinet / Train Key   ; Control Panel"<<endl;
    cout << "! Passenger    ~ Cat           4 2 7 Clue digits"<<endl;
    cout << "(The blueprint shows where objects started, not what you have already taken.)"<<endl;
}

static void printObjective(bool done, const char* text) {
   cout << (done ? "  [x] " : "  [ ] ") << text << '\n';
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    std::cout << "Objectives:"<<endl;
    printObjective(objectives[OBJ_MASTER_KEY],        "Collect the Master Key");
    printObjective(objectives[OBJ_CLUE_4],            "Find clue digit 4");
    printObjective(objectives[OBJ_CLUE_2],            "Find clue digit 2");
    printObjective(objectives[OBJ_CLUE_7],            "Find clue digit 7");
    printObjective(objectives[OBJ_CABINET_UNLOCKED],  "Unlock the cabinet");
    printObjective(objectives[OBJ_TRAIN_KEY],         "Collect the Train Key");
    printObjective(objectives[OBJ_FUSE_COLLECTED],    "Collect the Fuse");
    printObjective(objectives[OBJ_FUSE_INSTALLED],    "Install the Fuse in the Control Panel");
    printObjective(objectives[OBJ_LIFT_PASS],         "Collect the Lift Pass");
    printObjective(objectives[OBJ_LIFT2_ACTIVE],      "Get Lift 2 running");
    printObjective(objectives[OBJ_PASSENGER_RESCUED], "Rescue the passenger");
    printObjective(objectives[OBJ_CAT_CARRIER],       "Collect the Cat Carrier");
    printObjective(objectives[OBJ_CAT_SECURED],       "Secure the cat");
    printObjective(objectives[OBJ_TRAIN_PREPARED],    "Prepare the train");
    printObjective(objectives[OBJ_MISSION_WON],       "Board the last train with everyone");

    if (objectives[OBJ_MISSION_WON]) std::cout << "Status: MISSION ACCOMPLISHED"<<endl;
    else if (objectives[OBJ_MISSION_FAILED]) std::cout << "Status: MISSION FAILED"<<endl;
    else std::cout << "Status: in progress"<<endl;
}

void renderHelp() {
    cout << "Commands (not case sensitive):"<<endl;
    cout << "  move <floor> <room>   go to a neighbouring room, e.g. move 2 1  (also: go, m, F2-R1)"<<endl;
    cout << "  left / right          step to the room beside you"<<endl;
    cout << "  up / down             take the stairs or lift from this room"<<endl;
    cout << "  look                  show this room and its ways out (free)"<<endl;
    cout << "  inspect               search the room: finds clue digits and gives hints"<<endl;
    cout << "  collect <item>        pick up an item, by symbol or name, e.g. collect <  or  collect key"<<endl;
    cout << "  use <item>            use an item you carry, e.g. use fuse"<<endl;
    cout << "  unlock <code>         enter the 3-digit code on the cabinet"<<endl;
    cout << "  map                   building blueprint and the items still lying around (free)"<<endl;
    cout << "  status                objectives checklist (free)"<<endl;
    cout << "  save / load           write or restore " << SAVE_FILE << '\n';
    cout << "  help                  this list"<<endl;
    cout << "  quit                  end the game"<<endl;
    cout << "Item names: key, pack, toolkit, fuse, pass, medkit, card, carrier, token, trainkey"<<endl;
    cout << "Costs: door/stairs " << COST_MOVE_ORDINARY_ENERGY << " energy " << COST_MOVE_ORDINARY_TIME
              << " time | window " << COST_MOVE_WINDOW_ENERGY << '/' << COST_MOVE_WINDOW_TIME
              << " | lift " << COST_MOVE_LIFT_ENERGY << '/' << COST_MOVE_LIFT_TIME
              << " | inspect, collect, use " << COST_INSPECT_ENERGY << '/' << COST_INSPECT_TIME << " each"<<endl;
}

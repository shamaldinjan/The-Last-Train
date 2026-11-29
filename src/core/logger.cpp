#include "logger.h"
#include "level.h"
#include "util.h"
#include <fstream>
#include <iomanip>
#include <cstdlib>
using namespace std;

static const char SAVE_HEADER[] = "LAST_TRAIN_SAVE";
static const int SAVE_VERSION = 1;

static bool openForWriting(ofstream& file, const char* filename) {
    file.open(filename);
    if (file.is_open()) return true;

    char command[MAX_LINE_LEN];
    copyString(command, "mkdir ", MAX_LINE_LEN);
    copyString(command + stringLength(command), OUTPUT_DIR, MAX_LINE_LEN - stringLength(command));
    if (system(command) != 0) return false;

    file.clear();
    file.open(filename);
    return file.is_open();
}

static bool expectLabel(ifstream& file, const char* expected) {
    char label[MAX_NAME_LEN];
    file >> setw(MAX_NAME_LEN) >> label;
    return !file.fail() && stringEquals(label, expected);
}

bool saveGameStateToFile(const char* filename,
    int playerFloor, int playerRoom,
    int energy, int time, int score,
    const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
    const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ofstream file;
    if (!openForWriting(file, filename)) return false;

    file << SAVE_HEADER << ' ' << SAVE_VERSION << '\n';
    file << "POSITION " << playerFloor << ' ' << playerRoom << '\n';
    file << "RESOURCES " << energy << ' ' << time << ' ' << score << '\n';
    file << "EMERGENCY_TRIPS " << emergencyTripsLeft << '\n';

    file << "INVENTORY " << inventoryCount;
    for (int i = 0; i < inventoryCount; i++) file << ' ' << (int)inventory[i];
    file << '\n';

    file << "OBJECTIVES";
    for (int i = 0; i < NUM_OBJECTIVES; i++) file << ' ' << (objectives[i] ? 1 : 0);
    file << '\n';

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file << "ROOM " << (f + 1) << ' ' << (r + 1) << ' ' << entityCounts[f][r];
            for (int e = 0; e < entityCounts[f][r]; e++) file << ' ' << (int)roomEntities[f][r][e];
            file << '\n';
        }
    }

    file.flush();
    return !file.fail();
}

bool loadGameStateFromFile(const char* filename,
    int& playerFloor, int& playerRoom,
    int& energy, int& time, int& score,
    char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file.is_open()) return false;

    int version = 0;
    if (!expectLabel(file, SAVE_HEADER) || !(file >> version) || version != SAVE_VERSION) return false;

    int newFloor = 0, newRoom = 0, newEnergy = 0, newTime = 0, newScore = 0, newTrips = 0;
    if (!expectLabel(file, "POSITION") || !(file >> newFloor >> newRoom)) return false;
    if (!expectLabel(file, "RESOURCES") || !(file >> newEnergy >> newTime >> newScore)) return false;
    if (!expectLabel(file, "EMERGENCY_TRIPS") || !(file >> newTrips)) return false;
    if (!isValidRoom(newFloor, newRoom)) return false;
    if (newEnergy < 0 || newEnergy > MAX_ENERGY || newTime < 0 || newTime > MAX_TIME) return false;
    if (newScore < 0 || newTrips < 0) return false;

    char newInventory[MAX_INVENTORY_CAPACITY];
    int newInventoryCount = 0;
    if (!expectLabel(file, "INVENTORY") || !(file >> newInventoryCount)) return false;
    if (newInventoryCount < 0 || newInventoryCount > MAX_INVENTORY_CAPACITY) return false;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) newInventory[i] = ENT_NONE;
    for (int i = 0; i < newInventoryCount; i++) {
        int code = 0;
        if (!(file >> code) || code < 0 || code > 127 || !isKnownEntity((char)code)) return false;
        newInventory[i] = (char)code;
    }

    bool newObjectives[NUM_OBJECTIVES];
    if (!expectLabel(file, "OBJECTIVES")) return false;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        int flag = 0;
        if (!(file >> flag) || (flag != 0 && flag != 1)) return false;
        newObjectives[i] = (flag == 1);
    }

    char newEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int newCounts[NUM_FLOORS][ROOMS_PER_FLOOR];
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            int fileFloor = 0, fileRoom = 0, count = 0;
            if (!expectLabel(file, "ROOM") || !(file >> fileFloor >> fileRoom >> count)) return false;
            if (fileFloor != f + 1 || fileRoom != r + 1) return false;
            if (count < 0 || count > MAX_ENTITIES_PER_ROOM) return false;

            newCounts[f][r] = count;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) newEntities[f][r][e] = ENT_NONE;
            for (int e = 0; e < count; e++) {
                int code = 0;
                if (!(file >> code) || code < 0 || code > 127 || !isKnownEntity((char)code)) return false;
                newEntities[f][r][e] = (char)code;
            }
        }
    }

    playerFloor = newFloor;
    playerRoom = newRoom;
    energy = newEnergy;
    time = newTime;
    score = newScore;
    emergencyTripsLeft = newTrips;
    inventoryCount = newInventoryCount;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = newInventory[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = newObjectives[i];
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = newCounts[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = newEntities[f][r][e];
        }
    }
    return true;
}

static void writeObjectiveLine(ofstream& file, bool done, const char* text) {
    file << (done ? "  [x] " : "  [ ] ") << text << '\n';
}

void writeGameSummaryReport(const char* filename,
    int score, int remainingEnergy, int remainingTime,
    const bool objectives[NUM_OBJECTIVES], bool victory) {
    ofstream file;
    if (!openForWriting(file, filename)) return;

    file << "==========================================="<<endl;
    file << " THE LAST TRAIN - GAME SUMMARY"<<endl;
    file << "==========================================="<<endl;

    file << "Result: ";
    if (victory) {
        file << "MISSION ACCOMPLISHED - the last train left with everyone on board"<<endl;
    } else if (objectives[OBJ_MISSION_FAILED]) {
        file << "MISSION FAILED";
        if (remainingEnergy <= 0) file << " - out of energy";
        if (remainingTime <= 0) file << " - out of time";
        file << '\n';
    } else {
        file << "MISSION ABANDONED - the player quit before the end"<<endl;
    }

    file << "\nFinal score      : " << score << '\n';
    file << "Remaining energy : " << remainingEnergy << " / " << MAX_ENERGY << '\n';
    file << "Remaining time   : " << remainingTime << " / " << MAX_TIME << '\n';

    file << "\nObjectives:"<<endl;
    writeObjectiveLine(file, objectives[OBJ_MASTER_KEY], "Master Key collected");
    writeObjectiveLine(file, objectives[OBJ_CLUE_4], "Clue digit 4 found");
    writeObjectiveLine(file, objectives[OBJ_CLUE_2], "Clue digit 2 found");
    writeObjectiveLine(file, objectives[OBJ_CLUE_7], "Clue digit 7 found");
    writeObjectiveLine(file, objectives[OBJ_CABINET_UNLOCKED], "Cabinet unlocked");
    writeObjectiveLine(file, objectives[OBJ_TRAIN_KEY], "Train Key collected");
    writeObjectiveLine(file, objectives[OBJ_FUSE_COLLECTED], "Fuse collected");
    writeObjectiveLine(file, objectives[OBJ_FUSE_INSTALLED], "Fuse installed in the Control Panel");
    writeObjectiveLine(file, objectives[OBJ_LIFT_PASS], "Lift Pass collected");
    writeObjectiveLine(file, objectives[OBJ_LIFT2_ACTIVE], "Lift 2 operational");
    writeObjectiveLine(file, objectives[OBJ_PASSENGER_RESCUED], "Passenger rescued");
    writeObjectiveLine(file, objectives[OBJ_CAT_CARRIER], "Cat Carrier collected");
    writeObjectiveLine(file, objectives[OBJ_CAT_SECURED], "Cat secured");
    writeObjectiveLine(file, objectives[OBJ_TRAIN_PREPARED], "Train prepared");
    writeObjectiveLine(file, objectives[OBJ_MISSION_WON], "Mission won");

    int done = 0;
    for (int i = 0; i < OBJ_MISSION_FAILED; i++) {
        if (objectives[i]) done++;
    }
    file << "\nObjectives completed: " << done << " / " << OBJ_MISSION_FAILED << '\n';
}

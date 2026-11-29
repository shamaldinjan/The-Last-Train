#include "switches.h"
#include "physics.h"
#include "util.h"

bool canUseLift1(int fromFloor, int toFloor) {
    return fromFloor >= LIFT1_LOW_FLOOR && fromFloor <= LIFT1_HIGH_FLOOR &&
        toFloor >= LIFT1_LOW_FLOOR && toFloor <= LIFT1_HIGH_FLOOR;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    if (fromFloor == toFloor) return false;

    bool fromIsStop = false, toIsStop = false;
    for (int i = 0; i < NUM_LIFT2_STOPS; i++) {
        if (LIFT2_STOPS[i] == fromFloor) fromIsStop = true;
        if (LIFT2_STOPS[i] == toFloor) toIsStop = true;
    }
    if (!fromIsStop || !toIsStop) return false;

    return lift2Operational || emergencyTripsLeft > 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& score) {
    if (objectives[OBJ_FUSE_INSTALLED]) return false;
    if (!removeItem(inventory, inventoryCount, ENT_FUSE)) return false;

    objectives[OBJ_FUSE_INSTALLED] = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    if (objectives[OBJ_LIFT_PASS]) objectives[OBJ_LIFT2_ACTIVE] = true;
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) return false;
    return stringEquals(enteredCode, CABINET_CODE);
}

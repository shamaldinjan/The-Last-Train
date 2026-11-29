#include "physics.h"
#include "switches.h"
#include "level.h"
#include "util.h"

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outConnType) {
    outConnType = CONN_NONE;
    if (!isValidRoom(fromF, fromR) || !isValidRoom(toF, toR)) return false;
    if (fromF == toF && fromR == toR) return false;

    if (fromF == toF) {
        if (fromR - toR != 1 && toR - fromR != 1) return false;
        int leftRoom = (fromR < toR) ? fromR : toR;
        outConnType = horizontalConn[fromF - 1][leftRoom - 1];
        return outConnType != CONN_SOLID_WALL && outConnType != CONN_NONE;
    }

    if (fromR != toR) return false;
    int lowFloor = (fromF < toF) ? fromF : toF;
    int highFloor = (fromF < toF) ? toF : fromF;

    if (fromR == STAIR_ROOM && highFloor - lowFloor == 1) {
        for (int i = 0; i < NUM_STAIRCASES; i++) {
            if (STAIR_LOWER_FLOOR[i] == lowFloor) {
                outConnType = CONN_STAIRS;
                return true;
            }
        }
    }

    if ((fromR == LIFT1_LEFT_ROOM || fromR == LIFT1_RIGHT_ROOM) && canUseLift1(fromF, toF) &&
        horizontalConn[fromF - 1][LIFT1_LEFT_ROOM - 1] == CONN_LIFT1 &&
        horizontalConn[toF - 1][LIFT1_LEFT_ROOM - 1] == CONN_LIFT1) {
        outConnType = CONN_LIFT1;
        return true;
    }

    if (fromR == LIFT2_ROOM) {
        bool fromIsStop = false, toIsStop = false;
        for (int i = 0; i < NUM_LIFT2_STOPS; i++) {
            if (LIFT2_STOPS[i] == fromF) fromIsStop = true;
            if (LIFT2_STOPS[i] == toF) toIsStop = true;
        }
        if (fromIsStop && toIsStop) {
            outConnType = CONN_LIFT2;
            return true;
        }
    }
    return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
    const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
    int emergencyTripsLeft, bool lift2Operational) {
    if (!isValidRoom(targetFloor, targetRoom)) return false;

    switch (connType) {
        case CONN_DOOR:
        case CONN_WINDOW:
        case CONN_STAIRS:
        case CONN_LIFT1:
            return true;
        case CONN_LOCKED_DOOR:
            return unlockFloor3Door(inventory, inventoryCount);
        case CONN_LIFT2:
            if (lift2Operational) return true;
            return hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD) && emergencyTripsLeft > 0;
        default:
            return false;
    }
}

void getMoveCost(char connType, bool sameFloor, int& deltaEnergy, int& deltaTime) {
    if (connType == CONN_WINDOW) {
        deltaEnergy = COST_MOVE_WINDOW_ENERGY;
        deltaTime = COST_MOVE_WINDOW_TIME;
    } else if (connType == CONN_LIFT2 || (connType == CONN_LIFT1 && !sameFloor)) {
        deltaEnergy = COST_MOVE_LIFT_ENERGY;
        deltaTime = COST_MOVE_LIFT_TIME;
    } else {
        deltaEnergy = COST_MOVE_ORDINARY_ENERGY;
        deltaTime = COST_MOVE_ORDINARY_TIME;
    }
}

const char* getConnectionName(char connType, bool sameFloor) {
    switch (connType) {
        case CONN_DOOR: return "door";
        case CONN_WINDOW: return "window";
        case CONN_LOCKED_DOOR: return "locked door";
        case CONN_STAIRS: return "staircase";
        case CONN_LIFT1: return sameFloor ? "Lift 1 lobby" : "Lift 1";
        case CONN_LIFT2: return "Lift 2";
        case CONN_SOLID_WALL: return "solid wall";
        default: return "no connection";
    }
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;
    if (score < 0) score = 0;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++) {
        if (inventory[i] == itemSymbol) return true;
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY) return false;
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++) {
        if (inventory[i] == itemSymbol) {
            for (int j = i; j < inventoryCount - 1; j++) inventory[j] = inventory[j + 1];
            inventoryCount--;
            inventory[inventoryCount] = ENT_NONE;
            return true;
        }
    }
    return false;
}

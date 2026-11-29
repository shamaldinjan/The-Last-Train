#ifndef CONFIG_H
#define CONFIG_H

const int NUM_FLOORS = 5;
const int ROOMS_PER_FLOOR = 4;
const int TOTAL_ROOMS = 20;

const int MAX_ENERGY = 100;
const int MAX_TIME = 50;
const int INITIAL_ENERGY = 100;
const int INITIAL_TIME = 50;
const int INITIAL_SCORE = 0;

const int MAX_INVENTORY_CAPACITY = 10;
const int MAX_ENTITIES_PER_ROOM = 5;
const int MAX_NAME_LEN = 32;
const int MAX_LINE_LEN = 256;

const int COST_MOVE_ORDINARY_ENERGY = -2;
const int COST_MOVE_ORDINARY_TIME = -1;

const int COST_MOVE_WINDOW_ENERGY = -3;
const int COST_MOVE_WINDOW_TIME = -2;

const int COST_MOVE_LIFT_ENERGY = -4;
const int COST_MOVE_LIFT_TIME = -3;

const int COST_INSPECT_ENERGY = -1;
const int COST_INSPECT_TIME = -1;

const int COST_ITEM_PICKUP_ENERGY = -1;
const int COST_ITEM_PICKUP_TIME = -1;

const int COST_ITEM_USE_ENERGY = -1;
const int COST_ITEM_USE_TIME = -1;

const int BONUS_ENERGY_PACK = 25;
const int BONUS_EMERGENCY_TOOLKIT = 15;
const int BONUS_OBSERVATION_TOKEN = 15;

const int SCORE_KEY_COLLECT = 10;
const int SCORE_CLUE_FOUND = 10;
const int SCORE_CABINET_UNLOCK = 30;
const int SCORE_TRAIN_KEY = 10;
const int SCORE_RESCUE_PASSENGER = 100;
const int SCORE_SECURE_CAT = 100;
const int SCORE_INSTALL_FUSE = 20;
const int SCORE_LIFT_PASS = 20;
const int SCORE_PREPARE_TRAIN = 100;
const int SCORE_MISSION_VICTORY = 100;

const int STAIR_ROOM = 1;
const int NUM_STAIRCASES = 3;
const int STAIR_LOWER_FLOOR[NUM_STAIRCASES] = { 1, 2, 4 };

const int LIFT1_LOW_FLOOR = 1;
const int LIFT1_HIGH_FLOOR = 2;
const int LIFT1_LEFT_ROOM = 2;
const int LIFT1_RIGHT_ROOM = 3;

const int LIFT2_ROOM = 4;
const int NUM_LIFT2_STOPS = 3;
const int LIFT2_STOPS[NUM_LIFT2_STOPS] = { 2, 4, 5 };

const int EMERGENCY_CARD_TRIPS = 2;

const int TRAIN_PLATFORM_FLOOR = 1;
const int TRAIN_PLATFORM_ROOM = 1;

const int CABINET_CODE_LEN = 3;
const char CABINET_CODE[CABINET_CODE_LEN + 1] = "427";

const char BUILDING_MAP_FILE[] = "data/building.txt";
const char OUTPUT_DIR[] = "out";
const char SAVE_FILE[] = "out/savegame.txt";
const char SUMMARY_FILE[] = "out/game_summary.txt";

#endif

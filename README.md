# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

The game must be started from the project folder, because it reads `data/building.txt` and `data/initial-state.txt` by relative path. The `out/` folder is created on the first save.

## How to Play
You pick a starting room, then type one command per turn. Commands are not case sensitive.

| Command | What it does | Cost (energy / time) |
|---|---|---|
| `move <floor> <room>` (also `go`, `m`, `move F2-R1`) | go to a neighbouring room | door, stairs, Lift 1 lobby: 2 / 1; window: 3 / 2; lift ride: 4 / 3 |
| `left`, `right`, `up`, `down` | step sideways, or take the stairs or lift from this room | same as `move` |
| `look` | show the room and its ways out | free |
| `inspect` | search the room: records clue digits, gives hints | 1 / 1 |
| `collect <item>` | pick up an item by symbol or name (`collect <`, `collect key`) | 1 / 1 |
| `use <item>` | use an item you carry (`use fuse`) | 1 / 1 |
| `unlock <code>` | enter the cabinet code | free |
| `map` | blueprint with your position, plus the items still in the building | free |
| `status` | objectives checklist | free |
| `save`, `load` | write or restore `out/savegame.txt` | free |
| `help`, `quit` | command list, end the game | free |

Item names accepted in place of symbols: `key`, `pack`, `toolkit`, `fuse`, `pass`, `medkit`, `card`, `carrier`, `token`, `trainkey`.

## Game Rules
**Winning.** Be on the Train Platform (F1-R1) with the passenger rescued, the cat secured and the train prepared. **Losing.** Energy or time reaches 0 first.

- **Passenger (F4-R1):** use the Medical Kit in their room.
- **Cat (F3-R3):** use the Cat Carrier in its room.
- **Train:** use the Train Key on the Train Platform. The key is in the cabinet (F5-R1), which opens with the three clue digits. A clue is recorded by `inspect` in its room, and tells you its position in the code.
- **Locked door (Floor 3):** opens automatically while you carry the Master Key.
- **Staircases:** S1, S2 and S3 join Room 1 of Floors 1-2, 2-3 and 4-5. There is no staircase between Floors 3 and 4.
- **Lift 1:** sits between Rooms 2 and 3 on Floors 1 and 2. Walking through its lobby to the room beside you is an ordinary move; riding it to the same room on the other floor is a lift move.
- **Lift 2:** stops at Room 4 on Floors 2, 4 and 5. It runs once the Fuse is installed in the Control Panel (F3-R4) and you hold the Lift Pass. Before that, the Emergency Access Card allows 2 rides.
- **Energy Pack:** +25 energy. **Emergency Toolkit:** +15 energy and +15 time. **Observation Token:** +15 time. Energy and time never go above their maximum (100 and 50), so use these after you have spent some.

All costs, bonuses, score awards and the fixed locations above are constants in `include/config.h`.

## Sample Winning Run
Paste these lines one at a time (score 520, 10 time left). The first line chooses the starting room.

```
1 2
collect key
move 1 1
move 2 1
move 3 1
move 3 2
collect fuse
inspect
move 3 3
move 3 4
collect pass
use fuse
move 3 3
move 3 2
move 3 1
move 2 1
move 2 2
move 2 3
collect toolkit
use toolkit
move 2 4
move 4 4
move 4 3
inspect
move 4 4
move 5 4
collect token
use token
move 5 3
collect carrier
move 5 2
move 5 1
inspect
unlock 427
collect trainkey
move 4 1
move 4 2
collect medkit
move 4 1
use medkit
move 5 1
move 5 2
move 5 3
move 5 4
move 2 4
move 2 3
move 2 2
move 2 1
move 3 1
move 3 2
move 3 3
use carrier
move 3 2
move 3 1
move 2 1
move 1 1
use trainkey
```

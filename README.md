# Bengaluru Flood Alert and Rescue Router

Shows flooded roads on a map, finds the fastest safe route and decides who to rescue first. All logic is in C. The website sends each action to the C program and draws the reply.

## Run on a Mac

1. Open Terminal, type `cd ` (with a space), drag this folder in, press Enter.
2. Run `sh run.sh`
3. The website opens by itself. If not, open the address shown in Terminal.

Press Control + C to stop. If the compiler is missing, run `xcode-select --install` once. The street map needs internet. Without it, everything else still works.

| Command | What it does |
|---|---|
| `sh run.sh` | Website |
| `sh run.sh menu` | Same program in Terminal (backup) |
| `sh run.sh bench` | Steps needed: segment tree vs plain array |
| `sh run.sh test` | Tests every data structure |

## Folder layout

| Folder | Contents |
|---|---|
| `header/` | All header files (`.h`) |
| `src/` | All C source files (`.c`) |
| `tests/` | Tests for the data structures |
| `web/` | Website files |

## What is in each file

| Module | Files | Data structure | Job |
|---|---|---|---|
| 1 | `segtree.c`, `stack.c`, `bench.c` | Segment tree, stack | Highest level in a stretch, undo, speed test |
| 2 | `graph.c`, `minheap.c`, `queue.c` | Graph, Dijkstra, min heap, BFS, circular queue | Safe route, cut-off areas |
| 3 | `maxheap.c`, `hashtable.c`, `history.c` | Max heap, hash table, linked list | Most urgent, find by ID, completed rescues |
| Join | `city.c` | Uses all of them | Connects the modules |
| Display | `api.c`, `server.c`, `web/` | None | Sends results to the browser |

## Demo (about 3 minutes)

1. **Map:** Majestic to Bellandur is 46 min.
2. **Water levels:** raise Koramangala to 90. Four roads close. On **Map**, the route is now 51 min.
3. **Water levels > Rain:** press Heavy rain. The route becomes 56 min.
4. **Map > Cut-off areas:** Varthur can't be reached from any station.
5. **Rescue desk:** press Send nearest team. Meena's team leaves from Jayanagar, 36 min.
6. **Water levels > Levels:** press Undo.
7. **Data structures:** open any page to show the structure live.

## Limits

- Water levels are simulated. Travel times are estimates.
- Lines on the map join areas. They don't follow the exact streets.
- With 8 sensors, a plain array is just as good. The segment tree helps with many sensors.
- Data is lost when the program stops.

Map: OpenStreetMap contributors. Map library: Leaflet. Font: Hind.

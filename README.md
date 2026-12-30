# Bengaluru Flood Alert and Rescue Router

A flood rescue system written in C with a map-based web interface. It shows which roads are flooded, finds the fastest safe route and decides who should be rescued first.

## The problem

Heavy rain in Bengaluru can overflow stormwater drains and flood the roads beside them. A rescue team then needs to know:

1. Which roads are closed?
2. Which route is still safe?
3. Who needs help first?

This project answers all three.

## Features

- **Flood detection:** a road closes when the water beside it reaches 80% of drain capacity.
- **Safe routing:** finds the fastest route that avoids closed roads.
- **Cut-off areas:** lists places that no rescue station can reach by road.
- **Rescue desk:** serves the most urgent request first and searches requests by ID.
- **Undo:** reverses water level changes.
- **Live views:** shows each data structure as it changes.

## The model

| Item | Count |
|---|---|
| Water level sensors (simulated) | 8 |
| Areas | 14 |
| Roads | 23 |
| Rescue stations | 3 |

The model covers one stormwater drain from Majestic to Varthur.

## Data structures used

| Data structure | Used for | Time complexity |
|---|---|---|
| Segment Tree | Highest water level along a stretch | O(log n) query and update |
| Graph (adjacency list) | Areas and roads | O(V + E) space |
| Dijkstra's algorithm with Min Heap | Fastest safe route | O((V + E) log V) |
| BFS with Circular Queue | Cut-off areas | O(V + E) |
| Max Heap | Most urgent request | O(log n) insert and remove |
| Hash Table (chaining) | Find a request by ID | O(1) expected |
| Singly Linked List | Completed rescues | O(1) insert at head |
| Stack | Undo water level changes | O(1) push and pop |

## How it works

```mermaid
flowchart LR
    A[Water level changes] --> B[Segment Tree]
    B --> C[Close flooded roads]
    C --> D[BFS: cut-off areas]
    C --> E[Dijkstra: safe route]
    F[Rescue request] --> G[Max Heap]
    G --> H[Send nearest team]
    E --> H
```

The C program does all the calculations. A small local web server, also written in C, sends the results to the browser.

## Getting started

**Requirements:** macOS with Apple's command line tools. If the compiler is missing, run `xcode-select --install`.

```bash
git clone https://github.com/anshiijral/Bengaluru-Flood-Alert-and-Rescue-Router.git
cd Bengaluru-Flood-Alert-and-Rescue-Router
sh run.sh
```

The website opens in your browser. If it does not, open the address shown in Terminal. Press `Control + C` to stop.

| Command | What it does |
|---|---|
| `sh run.sh` | Starts the website |
| `sh run.sh menu` | Runs the program in Terminal |
| `sh run.sh bench` | Compares the segment tree with a plain array |
| `sh run.sh test` | Tests the data structures |

The street map needs an internet connection. Everything else works offline.

## Project structure

```
.
├── header/     Header files (.h)
├── src/        C source files (.c)
├── tests/      Data structure tests
├── web/        Website (HTML, CSS, JavaScript, Leaflet)
├── run.sh      Compile and run script
└── README.md
```

| Module | Source files | Job |
|---|---|---|
| Water levels | `segtree.c`, `stack.c`, `bench.c` | Range maximum, undo, speed test |
| Routing | `graph.c`, `minheap.c`, `queue.c` | Safe routes and cut-off areas |
| Rescue | `maxheap.c`, `hashtable.c`, `history.c` | Priority, search and history |
| Control | `city.c`, `main.c` | Connects the modules and starts the program |
| Communication | `server.c`, `api.c` | Sends results to the browser |

## Demo

| Step | Action | Result |
|---|---|---|
| 1 | Check the route from Majestic to Bellandur | 46 minutes |
| 2 | Raise the Koramangala sensor to 90% | 4 roads close, route takes 51 minutes |
| 3 | Apply the Heavy rain scenario | 8 roads close, route takes 56 minutes |
| 4 | Open Cut-off areas | Varthur cannot be reached |
| 5 | Send the nearest team from the Rescue desk | Meena's team leaves Jayanagar, 36 minutes |
| 6 | Press Undo | Previous water levels return |

## Segment Tree performance

Steps needed to find the highest level in a nearly full range:

| Sensors | Plain array | Segment tree |
|---|---|---|
| 8 | 6 | 11 |
| 100 | 98 | 25 |
| 1,000 | 998 | 37 |
| 10,000 | 9,998 | 53 |
| 1,00,000 | 99,998 | 65 |
| 10,00,000 | 9,99,998 | 77 |

With only 8 sensors a plain array is faster. The segment tree pays off as the number of sensors grows.

## Limitations

- Water levels are simulated and travel times are estimates.
- Lines on the map join areas and do not follow exact streets.
- Data is lost when the program stops.

## Future scope

- Real water level sensors and rainfall data
- The full city road network
- Live traffic in travel times
- Multiple rescue teams with limited capacity
- Saving requests and history to a file

## Team

| Name | USN |
|---|---|
| Anushka Sarkar | 1RV25CI030 |
| Anshi Ijral | 1RV25CI027 |
| Aditi Gorti | 1RV25CI011 |

**Guide:** Dr. Rajesh R M, Assistant Professor, Department of CSE, RV College of Engineering

Data Structures (CS233AI), Experiential Learning, 2026–2027

## Credits

Map data from [OpenStreetMap](https://www.openstreetmap.org) contributors. Map library: [Leaflet](https://leafletjs.com). Font: Hind.

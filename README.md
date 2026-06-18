# The Iron Nexus — Real-Time Railway Management System

**Language: C++17** (no STL containers — every data structure below is implemented from scratch)

A console-based railway management system where each module's data structure was chosen to match how that module is actually used, not for convenience. Trains, coaches, routes, seats, and the action log are all backed by hand-built structures — an AVL tree, a doubly linked list, a graph, a combined hash table + BST, and a stack — each justified by the access pattern it has to serve.

---


## Features

- Five independently menu-driven modules: Train Registry, Coach Management, Railway Network, Seat Management, and Operation Log
- Undo/redo support on registry operations, backed by the operation log
- Save/load persistence — each module can dump its state to a flat file and reload it
- Cross-platform colored console output: ANSI codes on Linux/macOS, with Windows virtual terminal processing enabled automatically on startup so colors render the same way there
- Zero STL containers — `std::vector`, `std::map`, etc. are intentionally not used anywhere; every structure above is hand-rolled

---

## How to Build & Run

With g++ (Linux/macOS/MinGW on Windows):
```
g++ -std=c++17 main.cpp -o iron_nexus
./iron_nexus
```

On Windows with MSVC, just open the folder in Visual Studio as a new project and add all the `.cpp`/`.h` files — no external dependencies or build system needed, everything is self-contained.

---

## File Structure

| File | Purpose |
|------|---------|
| `colors.h` | ANSI color codes + cross-platform shims (maps MSVC's `_s` "safe" string functions to standard equivalents under MinGW/g++) |
| `train_registry.h` | AVL tree of trains keyed by train ID |
| `coach_manager.h` | Doubly linked list of coaches, one list per train |
| `railway_network.h` | Station graph + Dijkstra's algorithm for shortest/fastest path |
| `seat_manager.h` | Hash table (open addressing) + BST for seat booking and lookup |
| `train_service.h` | Per-train route and seat-manager coordination |
| `operation_log.h` | Stack-based action log with undo/redo and save/load |
| `main.cpp` | Menu-driven console interface tying all five modules together |

---


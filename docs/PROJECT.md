# RideSim: Karachi Ride Dispatch Simulator

> **What this file is:** the single source of truth for the project's full scope. Hand it to any new Claude chat (or new teammate) and they should understand everything we're building, why, and how. It describes the **plan**, not progress.

---

## 1. The project in one paragraph

RideSim is a C++ desktop app that loads the **real road network** of an area (GIKI/Topi first, then Karachi) from OpenStreetMap data and does two things:

1. **Route planner (Phase 1 / MVP):** click two points on the map and watch Dijkstra or A\* **visibly explore the roads in real time** before the shortest path snaps in as a glowing line.
2. **Dispatch simulator (Phase 2):** hundreds of simulated cars drive around the real roads while simulated ride requests pop up. The system matches each request to the best free car, routes it, and animates the trip, like a mini Careem/inDrive/Uber backend, with live stats and a heatmap.

The cars and riders are fake. **The roads, routes, and algorithms are real.**

---

## 2. Requirements

**Registered title (must match exactly everywhere):** RideSim – Real-Map Route Planner & Ride Dispatch Simulator

| Member | Reg # | Degree |
|---|---|---|
| Hamza Hasan Khan | 2025260 | BSAI |
| Ali Ibrahim | 2025112 | BSAI |
| Amaan Iqbal | 2025124 | BSAI |
| Riyan Ahmed | 2025737 | BSAI |

C++17 · project due **one week before final exams** · official brief: `CS - 214 - DSA - Semester Project - F26 - BS(AI) - GIKI.pdf` (in `course/`, git-ignored).

**Marking:** forms + documentation 20% · coding & implementation 40% · **viva 40%**. Missing any deliverable on time = zero for that part.

### 2.1 Requirements from sir (and how we satisfy each)

| Requirement | How RideSim meets it |
|---|---|
| Arrays for storing data + sorting/searching | Node data, dist/parent arrays, sorting + binary search on ride history |
| Linked lists: **single, double, circular** | Singly: adjacency lists, hash chains. Doubly: free-driver pool, LRU cache. **Circular: recent-rides buffer** |
| **Stacks AND queues, each implemented with BOTH arrays and linked lists** | Array stack (path reconstruction) + linked-list stack (undo/redo). Circular-array queue (ride requests) + linked-list queue (BFS) |
| **Recursion** (e.g. tree traversal) | KD-tree build + nearest search, merge sort, quick sort, DFS |
| Sorting algorithms (bubble, insertion, merge...) | Merge sort, quick sort, insertion sort (small arrays / ride history) |
| Trees and graphs | KD-tree, binary heap; road network graph |
| Hash maps | OSM ID index, spatial grid, LRU cache |
| File handling | Map loads from files; every structure saves/loads (see §8) |
| Classes with nodes | Every DS is a class with its own node struct |
| Time complexity analysis | Complexity table in §7 |
| System time used | Every algorithm timed with `std::chrono`, shown live + exported to CSV |
| 1–2 DS used **extensively** (sort, search, traverse, insert, remove) | **Graph** and **Hash table** |
| Types of users + features + requirements per feature | Rider, Driver, Admin (see §6.0) |
| Up to 4 members | ✅ 4 members, confirmed by sir |

### 2.2 Deliverables & admin
- **Registration:** title posted on MS Teams + Microsoft Form submitted (done once, by Hamza).
- **Documentation:** sir's Word template, file `2025260_RideSim – Real-Map Route Planner & Ride Dispatch Simulator.docx`, lives in Hamza's **OneDrive** (`C:\Users\016\OneDrive - Higher Education Commission\`); sir has the share link, so edits there show up for him automatically. Rules: **Times New Roman, headings 14pt, text 12pt**, follow sir's section order:
  1. Main Features (currently filled with a rough estimate, marked as such)
  2. Types of Users & Requirements
  3. Requirements Breakdown (1.1, 1.2 ...)
  4. Features to Coding Matrix (DS used, operation, complexity, # variables/objects, # functions, LOC)
  5. Project Screenshots

  Fill sections only as things actually get built. At the end, also upload a **PDF** of the doc to GitHub.
- **GitHub:** public repo `RideSim` on Hamza's account (`hamzi13`). ⚠️ Sir checks it: **every member must have commits**, and commits must be **spread over different days/weeks**, not dumped at once.

### 2.3 Open questions for sir
- What exactly does "file handling with all DS" mean? (a) each DS saves/loads itself, or (b) the project uses files generally. **We design for (a)** so we're covered either way.
- Is a one-time Python preprocessing script (to download the map) acceptable, given all project logic is in C++?

---

## 3. Golden rules

1. **We write our own data structures.** Heap, hash table, linked list, queue, stack, KD-tree, graph, and dynamic arrays are all hand-written. STL containers (`std::vector`, `std::unordered_map`, `std::priority_queue`, ...) are allowed **only as benchmark baselines** to compare against. Incidental std stuff (`std::string`, `fstream`, `sstream`, `chrono`, `<cmath>`, `<random>`) is fine.
2. **Every structure is load-bearing.** If removing it doesn't break or slow something, it doesn't belong.
3. **Every choice must be defensible in a viva.** Each member owns specific structures and must be able to explain, trace, and justify them.
4. **Measure, don't claim.** Wherever we say "faster", there's a timing to back it up. The benchmark tables are the centerpiece of the report.
5. **Legible in 20 seconds.** Someone watching the demo for 20 seconds should understand what's happening.
6. **Small map first.** Everything is built and debugged on GIKI/Topi (~600 nodes) before scaling to Karachi.
7. **Everyone commits, often.** Each member pushes their own work to GitHub regularly, from their own account, on different days.

---

## 4. Tech stack & setup

| Tool | Purpose |
|---|---|
| **C++17** | All project logic |
| **CLion** (bundled MinGW + CMake) | IDE + compiler for everyone |
| **CMake + FetchContent** | Downloads and builds raylib (and later Dear ImGui) automatically. Nobody installs libraries by hand. |
| **raylib 5.5** | Window, drawing, input, animation, 2D camera (pan/zoom) |
| **Dear ImGui** (via `rlImGui`) | Side panels, buttons, sliders, stats. Added in Phase 1 polish. |
| **Python + osmnx** | One-time map download → CSV export. Only needed by whoever regenerates the map. |
| **Git + GitHub** | Shared code (public repo, sir checks it) |

### 4.1 Setup gotchas (learned the hard way)
- **Don't use old MinGW** (e.g. `MinGW.org GCC 6.3.0`, 32-bit, 2016). It breaks with modern raylib. Use CLion's **bundled** MinGW (Settings → Build → Toolchains → "MinGW (Bundled)").
- **Run configuration must target `ridesim`**, not `glfw` (glfw is a raylib dependency, not a program).
- **Working directory:** CLion runs the exe from `cmake-build-debug/`, so relative paths like `data/nodes.csv` fail silently. Set Run → Edit Configurations → Working directory = project root.
- **PVS-Studio plugin** pops up errors. Disable it in Settings → Plugins.
- **`.gitignore`** must have no leading spaces:
  ```
  cmake-build-*/
  .idea/
  .PVS-Studio/
  cache/
  course/
  *.docx
  ~$*
  ```
- The first CMake load takes a few minutes (it downloads and builds raylib).

### 4.2 CMakeLists.txt (base)
```cmake
cmake_minimum_required(VERSION 3.20)
project(RideSim C CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)

add_executable(ridesim src/main.cpp ...)   # every .cpp in src/ listed here
target_link_libraries(ridesim raylib)
```

---

## 5. Every data structure and its real job

| DS | Where it's used | Why it's genuinely needed |
|---|---|---|
| **Array** (own dynamic array) | Node coordinates, `dist[]`, `parent[]`, `visited[]`, car list, edge list, heap storage | O(1) indexed access. Everything else is built on arrays. |
| **Linked list** (singly + doubly + **circular**) | (1) Graph adjacency lists, (2) hash table chains, (3) **free-car pool** (doubly linked, O(1) removal), (4) **LRU route cache** (doubly), (5) **recent rides** (circular: the newest ride overwrites the oldest) | Cars constantly join/leave the free pool, which needs O(1) insert/remove from the middle. Adjacency lists need O(1) insert and easy remove for road closures. |
| **Stack** (**array version AND linked-list version**) | Array stack: path reconstruction (parent pointers give the path backwards, the stack flips it). Linked-list stack: **undo/redo** for road closures (two stacks, unbounded). Also DFS. | LIFO is exactly what reversing a path and undoing actions need. Two implementations = sir's requirement + a benchmark. |
| **Queue** (**circular-array version AND linked-list version**) | Circular-array queue: **ride requests** waiting FIFO. Linked-list queue: BFS to find unreachable road "islands" | First-come-first-served is the fair dispatch rule. BFS needs a queue. |
| **Tree** | (1) **KD-tree** for "which road node is nearest to my click / this rider" (built and searched **recursively**), (2) binary heap (a complete binary tree in an array) | Brute-force nearest search over all nodes on every click/request is O(n). The KD-tree makes it ~O(log n). |
| **Heap** (own binary min-heap, template) | (1) Dijkstra/A\* frontier, (2) **simulation event clock** (next event in time order) | Without a heap, Dijkstra is O(V²). With it, O((V+E) log V). Matters a lot on a city-sized graph. |
| **Graph** ⭐ (directed, weighted, adjacency list) | The road network: intersections = nodes, road segments = edges (weight = length in metres). One-way streets are respected. | It IS the problem. |
| **Hash table** ⭐ (own, separate chaining, rehash at load factor > 0.75) | (1) **OSM ID → array index** (IDs are ~10-digit numbers), (2) **spatial grid**: cell → cars in that cell, (3) car ID → car record, (4) LRU cache lookup | You can't make an array of size 10¹⁰. Converting IDs by linear search is O(n) per lookup, which crawls on Karachi. |

### 5.1 "Extensive use" breakdown
**Graph:**
- insert: load roads, reopen a closed road
- remove: close a road
- search: Dijkstra, A\*, BFS, DFS
- traverse: BFS/DFS connectivity, cars walking along edges
- sort: neighbours are sorted when building and saving

**Hash table:**
- insert: index every node, place cars into grid cells
- remove: cars leaving a cell, cache eviction
- search: every ID lookup, every nearby-car lookup
- traverse: rehashing, save to file
- sort: dumped entries are sorted for deterministic save files and reports

**Recursion:** KD-tree build + search, merge sort, quick sort, DFS.

**Sorting** (own **merge sort** + **quick sort** + **insertion sort**):
- KD-tree build (median splits)
- Ranking trips by wait time for stats
- Sorting benchmark results
- Optional: compare merge sort vs quick sort on real data in the report

**Searching:**
- Hash lookups
- KD-tree nearest neighbour
- Binary search on sorted arrays (e.g. sorted trip times for percentile stats)
- Graph search

---

## 6. Features: full scope

### 6.0 Types of users (sir requires these)
- **Rider:** picks pickup and drop-off on the map, sees route + distance + estimated time + **fare** before booking, books or cancels a waiting request, watches the assigned car arrive, views ride history.
- **Captain (Driver):** goes online/offline (joins/leaves the free pool), automatically gets the nearest request, follows the shortest route to pickup then destination, trips and earnings recorded. (Drivers are simulated.)
- **Admin (City Operator):** loads the map, closes/reopens roads with undo/redo, controls the sim (car count, request rate, speed), switches algorithm/matching strategy, views heatmap + stats, runs speed tests, saves/loads system state.

**Fare formula (sir's own example):** `fare = 5 × minutes + 40 × km`, shown to rider and driver, saved with the ride record.

**Features as registered in the form (rough, may change):**
1. Real Karachi road map with zoom and pan
2. Shortest route finder (Dijkstra and A*) with live animation
3. Ride booking by picking pickup and drop-off points on the map
4. Automatic matching of rider with the nearest free driver
5. Automatic fare calculation
6. Live tracking of cars on the map
7. Road closures with undo / redo
8. Demand heatmap showing busy and free areas
9. Ride history and system data saved to files
10. Admin panel with live stats and speed tests

### Phase 1: Route planner = **MVP (must finish)**
1. **Load the map** from `data/nodes.csv` + `data/edges.csv` with our own loader into our own structures (hash table converts OSM IDs to indices).
2. **Draw the map:** dark background, roads as thin lines, lat/lon projected to screen (y flipped), with padding.
3. **Pan & zoom** with raylib `Camera2D`.
4. **Click to pick start/end.** The KD-tree snaps the click to the nearest road node.
5. **Dijkstra, animated.** It expands N nodes per frame:
   - frontier edges glow **orange**
   - settled edges fade **dim**
   - the final path snaps in **bright neon**
6. **A\* toggle.** Heuristic = straight-line (haversine) distance to the goal. It's admissible because no road is shorter than a straight line. The wave visibly leans toward the goal.
7. **Stats panel:** time taken (ms), nodes visited, path length (km), for each algorithm, side by side.
8. **Road closures:** click a road to close it (it turns red) and the route recalculates. Undo/redo with stacks.
9. **Animation controls:** speed slider, instant mode, step-by-step mode.
10. **Save/load:** road closures and last route saved to file and restored on load.
11. **Benchmark mode:** runs N random routes and writes timings to `benchmarks/*.csv`.

✅ **MVP done = all 11 above working smoothly on GIKI/Topi, plus loading Karachi without crashing.**

### Phase 2: Dispatch simulator (the upgrade)
1. **Cars:** spawn K cars on random reachable nodes. Each car has a state: `IDLE` → `TO_PICKUP` → `ON_TRIP` → `IDLE`. Cars move along their route edges at a set speed, interpolating position each frame.
2. **Ride requests:** generated over time (random nodes, weighted toward hotspots like universities and malls), shown as pulsing pins, waiting in a FIFO queue.
3. **Finding nearby cars:** the spatial grid (hash: cell → linked list of free cars) gives O(1) updates as cars move. We search the rider's cell and neighbouring cells.
4. **Matching** (two strategies, for the experiment):
   - **Strategy A (straight-line):** pick the nearest free car by straight-line distance.
   - **Strategy B (road distance):** take the k nearest candidates, run A\* for each, and pick the one with the shortest actual drive.
5. **Simulation clock:** an event min-heap (request arrivals, pickups, drop-offs) processed in time order. A speed slider runs 1× to 10×.
6. **Live stats:** average and max wait time, trips completed, idle cars, requests waiting, algorithm timings.
7. **Heatmap overlay:** grid cells coloured by supply vs demand (free cars vs waiting requests). Red = more requests than cars (a "surge" cell).
8. **LRU route cache:** recently computed routes are reused (doubly linked list + hash table), and the hit rate is shown in stats.
9. **Experiment:** run Strategy A vs B on the same seed, same city, same requests, and compare average wait times. This goes in the report.
10. **Save/load sim state:** cars, pending request queue, stats, and seed are written to file and resumed.
11. **Rider booking UI:** the user can act as a rider: click pickup + drop-off, see route/time/**fare**, confirm or cancel, watch the matched car arrive.
12. **Ride history:** every completed ride (rider, driver, pickup, drop-off, distance, time, fare) saved to file; recent rides kept in a circular linked list; history sortable and searchable.

### Stretch goals (only if everything above is done)
- Bidirectional Dijkstra
- Hexagonal grid (like Uber's H3) instead of square cells
- Trie for place-name search with autocomplete (needs POI export)
- Cars going "offline" with expiry timers
- WebAssembly build (raylib supports it) to host the demo on a website
- Surge pricing display

### Explicitly out of scope
Real GPS/live data, networking, multiple machines, Kafka/Redis/sharding, user accounts, payments, the whole-world map.

---

## 7. Algorithms & time complexity

V = road nodes, E = road edges, C = cars, k = candidate cars, n = items generally.

| Algorithm / Operation | Complexity | Why |
|---|---|---|
| Load nodes/edges from CSV | O(V + E) | One pass per line (two passes for count + fill) |
| Hash insert / lookup / delete | O(1) avg, O(n) worst | Chains stay short while load factor < 0.75 |
| Rehash | O(n) | Every entry reinserted, amortised O(1) per insert |
| Linear-search ID lookup (baseline) | O(V) per lookup → O(E·V) total | What we compare the hash table against |
| Dijkstra with binary heap | O((V + E) log V) | Each push/pop costs log V |
| Dijkstra with linear scan (baseline) | O(V²) | Finding the min each step is O(V) |
| A\* | O((V + E) log V) worst, far fewer visits in practice | The heuristic steers it toward the goal |
| BFS / DFS | O(V + E) | Each node/edge seen once |
| Path reconstruction (stack) | O(path length) | Push parents, pop to reverse |
| Heap push / pop | O(log n) | Sift up/down the tree height |
| KD-tree build | O(n log n) | Sort-based median splits per level |
| KD-tree nearest neighbour | O(log n) avg, O(n) worst | Prunes branches that can't be closer |
| Spatial grid update (car moves cell) | O(1) | Hash cell → remove from one list, add to another |
| Nearby cars via grid | O(cars in nearby cells) | Only checks local cells |
| Nearest car brute force (baseline) | O(C) | Checks every car |
| Matching Strategy B | O(k · (V+E) log V) worst | k A\* runs |
| Close / reopen road | O(deg(v)) | Find edge in the adjacency list |
| Queue enqueue / dequeue | O(1) | Circular array |
| Free-pool add / remove (doubly LL) | O(1) | Removal via a stored node pointer |
| LRU cache get / put | O(1) | Hash finds the node, LL moves it to the front |
| Merge sort | O(n log n) | Always, stable |
| Insertion sort | O(n²) worst, O(n) nearly sorted | Good for small or almost-sorted arrays |
| Fare calculation | O(1) | Formula on route distance/time |
| Quick sort | O(n log n) avg, O(n²) worst | Pivot choice matters |
| Binary search | O(log n) | Halves the range each step |

### 7.1 Planned benchmarks (report centerpiece)
1. **OSM ID → index:** linear search vs our hash table vs `std::unordered_map`, on GIKI and Karachi.
2. **Shortest path:** Dijkstra (linear scan) vs Dijkstra (our heap) vs A\*, over many random pairs: time + nodes visited.
3. **Our heap vs `std::priority_queue`** inside Dijkstra.
4. **Nearest car:** brute force vs spatial grid vs KD-tree, at 100 / 1,000 / 10,000 cars.
5. **Matching Strategy A vs B:** average and max wait time.
6. **Merge sort vs quick sort** on real data (optional).

All timings use `std::chrono::high_resolution_clock`, averaged over repeated runs, and exported to CSV.

---

## 8. File handling plan (every DS touches files)

| File | Format | DS involved |
|---|---|---|
| `data/nodes.csv` | `osmid,y,x` (id, lat, lon), with header | Array, Hash table |
| `data/edges.csv` | `u,v,length` (from id, to id, metres), with header | Graph (adjacency linked lists) |
| `saves/closures.txt` | Closed edges + undo history | Graph, Stack |
| `saves/kdtree.txt` | Serialized tree (pre-order) so it doesn't need rebuilding | Tree |
| `saves/hash_index.txt` | Dumped ID→index table | Hash table |
| `saves/sim_state.txt` | Cars, pending requests, clock, seed | Array, Queue, Linked list, Heap |
| `saves/route_cache.txt` | LRU cache contents in order | Linked list, Hash |
| `benchmarks/*.csv` | Timing results | All |

**Map data facts:**
- Edges are **directed**. Two-way roads appear twice (u→v and v→u), and one-way streets appear once.
- `length` is in **metres**.
- OSM IDs exceed `int`, so always use `long long`.
- GIKI/Topi export ≈ 609 nodes, 1438 edges.

**Map export script** (`export_map.py`, run from the project root):
```python
import osmnx as ox
G = ox.graph_from_point((34.069, 72.644), dist=4000, network_type="drive")   # GIKI + Topi
nodes, edges = ox.graph_to_gdfs(G)
nodes[["y", "x"]].to_csv("data/nodes.csv")
edges.reset_index()[["u", "v", "length"]].to_csv("data/edges.csv", index=False)
print(len(nodes), "nodes,", len(edges), "edges")
```
For Karachi: `ox.graph_from_place("Karachi, Pakistan", network_type="drive")`, saved to separate files (e.g. `data/karachi_nodes.csv`). osmnx creates a `cache/` folder, which is git-ignored.

---

## 9. Architecture & folder structure (target)

```
RideSim/
├── CMakeLists.txt
├── .gitignore
├── export_map.py       map download script
├── docs/               PROJECT.md (this file), PROGRESS.md, TEAM_GUIDE.md
├── course/             sir's brief, template, PDFs (git-ignored, local only)
├── data/               map CSVs (committed)
├── saves/              save files
├── benchmarks/         timing CSVs
└── src/
    ├── main.cpp        game loop only
    ├── MapTypes.h      Node, Edge structs
    ├── MapLoader.*     CSV -> structures
    ├── Renderer.*      projection, drawing
    ├── ds/             our own data structures
    │   ├── DynamicArray.h
    │   ├── LinkedList.h
    │   ├── Stack.h
    │   ├── Queue.h
    │   ├── MinHeap.h
    │   ├── HashTable.h
    │   ├── KDTree.*
    │   └── Sort.h
    ├── graph/          Graph, Dijkstra, A*, BFS/DFS
    ├── sim/            cars, dispatch, grid, cache
    ├── io/             save/load per structure
    ├── bench/          timer, benchmark runner
    └── ui/             panels, heatmap, animations
```

**Core structs (`MapTypes.h`):**
```cpp
struct Node { long long osmId; double lat, lon; };
struct Edge { int from, to; float length; };   // from/to = array INDICES, not osmIds
```

**What goes where:**
- `ds/`: `LinkedList.h` has singly + doubly; `Queue.h` is a circular array; `HashTable.h` uses separate chaining; `Sort.h` has merge sort, quick sort, binary search.
- `sim/`: Car, Request, Dispatcher, EventClock, SpatialGrid, LRUCache.
- `data/` is committed so teammates don't need Python.

**Key design decisions:**
- **Edges store array indices, not OSM IDs.** The hash table converts IDs once at load time.
- **Arrays sized by a two-pass read:** the first pass counts lines, then `new T[count]`, and the second pass fills. Always `delete[]`.
- **The game loop drives animation.** Algorithms are written so they can advance a few steps per frame (stepwise Dijkstra/A\*), which is what makes the "watch it explore" visual possible.
- **Projection:** `x = (lon − minLon)/(maxLon − minLon) · width`, `y = (1 − (lat − minLat)/(maxLat − minLat)) · height`, plus padding. Raylib's y grows **downward**, hence the flip.

---

## 10. Team split (4 people, split by data structure, not by layer)

Members: Hamza Hasan Khan, Ali Ibrahim, Amaan Iqbal, Riyan Ahmed. **Who takes which role (A–D) is not decided yet.**

Each person owns, implements, and **defends in the viva** their structures (viva = 40% of marks).

| Person | Owns | Data structures |
|---|---|---|
| **A: Routing** | Graph, Dijkstra (heap + linear-scan baseline), A\*, BFS/DFS, path reconstruction, road closures + undo/redo | Graph ⭐, Heap, Stack (array + LL) |
| **B: Lookup & Space** | Hash table, OSM ID index, KD-tree (recursive), spatial grid, nearest-node/nearest-car search + benchmarks | Hash table ⭐, Tree (KD), Array |
| **C: Simulation & Riders** | Cars, request queue, free-car pool, event clock, matching A/B, rider booking, fare, LRU cache, stats, experiment | Queue (array + LL), Linked list (doubly), Heap (reuse) |
| **D: Files, History & Visuals** | Map loader, all save/load (§8), ride history (circular LL, sorting, binary search), rendering, camera, animations, ImGui panels, heatmap, benchmark CSV export | Array, Circular LL, Sorting, file I/O for every DS |

Shared: everyone writes the complexity and benchmark section for their own structures in the report.

---

## 11. Build order (roadmap, not progress)

**Phase 1 (MVP):**
0. Connect the local project to the GitHub repo, first push, add the 3 teammates as collaborators
1. Window opens on all 4 laptops
2. Load CSVs → print counts (expect 609 / 1438)
3. Draw roads + pan/zoom
4. Own hash table replaces the linear ID search (first benchmark!)
5. Graph adjacency list + Dijkstra with our heap
6. Animate Dijkstra step-by-step
7. KD-tree click snapping
8. A\* + side-by-side stats
9. Road closures + undo/redo
10. ImGui panels, save/load, benchmark mode
11. Scale to Karachi

**Phase 2:** cars → requests + queue → spatial grid → matching A/B → event clock → stats → heatmap → LRU cache → experiment → save/load sim.

**Final week:** report (complexities, benchmark tables, screenshots), demo rehearsal, viva prep.

---

## 12. Demo script (what examiners see)

1. Open the app: dark Karachi map. *"These are Karachi's real roads, X nodes and Y edges, loaded from files into our own graph and hash table."*
2. Click two points → Dijkstra floods outward → path snaps in. Show the timing.
3. Toggle A\* → it beelines toward the goal. Show the timing and visit count next to Dijkstra's.
4. Close a road → the route recalculates around it → undo.
5. Switch to sim → cars driving, requests popping, matching lines shooting out, heatmap turning red in busy areas.
6. Crank the speed to 10× → rush hour.
7. Show the benchmark tables + the Strategy A vs B result.

---

## 13. Glossary

- **Dijkstra:** shortest path that always expands the closest unexplored node next (needs a min-heap).
- **A\* (A-star):** Dijkstra plus a guess of the remaining distance (the heuristic), so it heads toward the goal.
- **Admissible heuristic:** never overestimates the true distance, which guarantees A\* still finds the shortest path.
- **Haversine:** formula for straight-line distance between two lat/lon points on Earth.
- **KD-tree:** a binary tree that alternately splits space by x and y, for fast nearest-point search.
- **Spatial grid:** the map divided into cells, with a hash from cell → things inside it.
- **LRU cache:** keeps the most recently used items and evicts the least recently used.
- **Load factor:** entries ÷ buckets in a hash table. When it's too high, chains get long, so we rehash.
- **OSM / osmnx:** OpenStreetMap (free world map data) / the Python library that downloads it as a graph.
- **Event-driven simulation:** instead of ticking every millisecond, jump to the next scheduled event from a min-heap.

---

## 14. Notes for any AI assistant helping on this project

- This is a **graded course project**. **Don't hand over finished implementations** of the data structures or algorithms. Guide: explain the concept, point at the exact bug/line, give hints that escalate only if someone is truly stuck. Reviewing and critiquing code we wrote is encouraged.
- Setup/config/boilerplate (CMake, IDE settings, build errors) can be given directly.
- **Go one step at a time.** Don't bundle multiple steps into one reply during setup/building. Explain calmly, wait for confirmation, then continue.
- When code is shown, keep it **plain and student-style**, not over-engineered.
- C++17 only for project code. Output with `std::cout` (no `printf` / C-style I/O). Respect the golden rules in §3 (own DS, STL only as baselines).
- Before suggesting anything, read `PROGRESS.md` and check the actual files in the project folder. Don't assume what's been built.
- At the end of a session, update `PROGRESS.md` (done / in progress / next step / decisions / known issues).
- The documentation Word file lives in Hamza's OneDrive folder (see §2.2). Edit it in place; never create a new copy (that breaks sir's link). Ask Hamza to close Word first, or the file is locked.
- Casual, direct tone. Honest pushback is welcome.

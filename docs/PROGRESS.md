# RideSim: Progress Log

> Read `PROJECT.md` for the full plan. This file only tracks **where we are**. Update it at the end of every work session.

_Last updated: 15 Nov 2026_

---

## ✅ Done

**Setup (Hamza's laptop)**
- CLion installed, using its **bundled MinGW** (the old MinGW.org GCC 6.3 on the PC is NOT used).
- `CMakeLists.txt` fetches **raylib 5.5** via FetchContent. The build works.
- The test window ("RideSim is alive", dark background, orange dot) runs. Run config target = `ridesim` (not `glfw`).
- PVS-Studio plugin disabled.
- `.gitignore` fixed (`cmake-build-*/`, `.idea/`, `.PVS-Studio/`, `cache/`).
- Python + osmnx installed. `export_map.py` exported GIKI/Topi → `data/nodes.csv` (609 nodes) + `data/edges.csv` (1438 edges).

**Code skeleton (`src/`)**
- `main.cpp`: test window only.
- `MapLoader.h/.cpp`, `Renderer.h/.cpp`, `MapTypes.h`: **empty CLion templates** (include guards only). Nothing written yet.

**Course admin**
- Title registered on MS Teams: *RideSim – Real-Map Route Planner & Ride Dispatch Simulator*
- Microsoft Form filled (15 Nov) with title, description, 10 features, 4 members, GitHub link, OneDrive doc link.
- Documentation Word file created from sir's template, in OneDrive (`C:\Users\016\OneDrive - Higher Education Commission\2025260_RideSim – Real-Map Route Planner & Ride Dispatch Simulator.docx`). Title + members filled; Main Features filled as a **rough estimate** (marked with a note). Other sections empty on purpose.
- Public GitHub repo created: `hamzi13/RideSim` (README only, **empty otherwise**).

---

## 🔶 Not done yet / loose ends
- Local project folder **not connected** to the GitHub repo yet. No code pushed.
- Teammates (Ali, Amaan, Riyan) **not added** as collaborators. Their laptops are not set up yet.
- CLion **working directory** (Run → Edit Configurations → project root) is probably not set yet. Check before loading CSVs.
- Roles A–D (PROJECT.md §10) **not assigned** yet.
- Project folder has an old copy of the documentation `.docx`. The real one is in OneDrive, so remove or ignore the local copy to avoid confusion.
- Decide whether sir's brief PDF, the template `.docx`, `PROJECT.pdf` and `Claude outputs/` go in the repo or into `.gitignore`.
- Open questions for sir: PROJECT.md §2.3.

---

## ▶️ Next step
**Connect the project to GitHub and do the first push** (PROJECT.md §11, step 0), then add the 3 teammates as collaborators. After that, step 2: write `MapTypes.h` + the CSV loader and print the counts (expect 609 / 1438).

---

## 📝 Decisions log
- 1 Nov: Project locked: route planner → dispatch simulator on real map data.
- 2 Nov: CLion + bundled MinGW chosen (VS Code + old MinGW rejected). The project stays on D:, not in OneDrive.
- 14 Nov: Sir's brief read. Added: Rider/Driver/Admin users, fare formula, stacks/queues in both array and LL versions, circular LL, recursion, insertion sort, GitHub commit rules.
- 15 Nov: Documentation kept minimal for now: only fill sections as features actually get built.

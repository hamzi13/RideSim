# RideSim: Progress Log

> Read `docs/PROJECT.md` for the full plan and `docs/TEAM_GUIDE.md` for setup + Git rules. This file only tracks **where we are**. Update it at the end of every work session.

_Last updated: 19 Nov 2026_

---

## ✅ Done

**Setup (Hamza's laptop)**
- CLion with its **bundled MinGW**. `CMakeLists.txt` fetches **raylib 5.5**, and the build works.
- Run config: target = `ridesim`, **working directory = project root** (set 15 Nov).
- PVS-Studio disabled. Python + osmnx installed. `export_map.py` exported GIKI/Topi → `data/nodes.csv` (609 nodes) + `data/edges.csv` (1438 edges).

**Repo & team**
- Folder reorganised: `docs/` (PROJECT.md, PROGRESS.md, TEAM_GUIDE.md, committed) and `course/` (sir's brief, template, old doc copy, PROJECT.pdf, Hamza's personal notebook, **git-ignored**). `Claude outputs/` deleted.
- `.gitignore`: `cmake-build-*/`, `.idea/`, `.PVS-Studio/`, `cache/`, `course/`, `*.docx`, `~$*`
- `docs/TEAM_GUIDE.md` written: laptop setup, branch + pull request workflow, commit rules, Git and build fixes.
- Local folder connected to `hamzi13/RideSim`, first push to `main` done (15 Nov).
- Ali, Amaan, Riyan added as collaborators. Mandatory rules posted in the group chat.

**Code (on branch `hamza/map-loader`)**
- `MapTypes.h`: `Node { long long osmId; double lat, lon; }` and `Edge { int from, to; float length; }`. Done.
- `MapLoader.h/.cpp`:
  - `countLines(path)`: counts lines, prints an error and returns -1 if the file can't open. Verified: 610 lines.
  - `loadNodes(path, count)`: two-pass read. Count → `new Node[count]` (returns `nullptr` if count < 1) → reopens the file, skips the header, reads the **first** data row, and splits it into 3 pieces with `stringstream` + `getline(ss, piece, ',')`. Verified: `nodeCount: 609`.
- `main.cpp`: calls `loadNodes`, prints the count, `delete[] nodes` after `CloseWindow()`.
- All output switched from `printf` to `std::cout` (19 Nov). No C-style I/O left in `src/`.

**Course admin**
- Title registered on MS Teams, Microsoft Form submitted (15 Nov).
- Documentation Word file in OneDrive (title + members filled, Main Features marked as a rough estimate).

---

## 🔶 In progress
- `loadNodes` pass 2 is half done: it splits the first row into pieces and prints them, but doesn't yet convert them to numbers or store them, and doesn't loop over all rows.
- Latest changes (cout switch, the splitting code) are **not committed yet** on `hamza/map-loader`.

## 🔶 Loose ends
- Teammates' laptops not set up yet (they should follow `docs/TEAM_GUIDE.md` §1).
- Roles A–D (PROJECT.md §10) not assigned yet. Asked the team to pick.
- Open questions for sir: PROJECT.md §2.3.

---

## ▶️ Next step
Finish `loadNodes` pass 2:
1. Convert the 3 pieces to numbers (`std::stoll` → `osmId`, `std::stod` → `lat`, `std::stod` → `lon`). Remember the file order is `osmid, y, x` and **y = lat**.
2. Store them in `nodes[0]` and print `nodes[0]` to verify it against the first CSV row.
3. Wrap it in a loop over all rows (`nodes[i]`, i = 0 … count-1), then print the first and last node.
4. Remove the debug prints, commit, push the branch, and open a PR.

After that: load `edges.csv` (this needs OSM ID → array index, using a linear-search baseline first, then our own hash table).

---

## 📝 Decisions log
- 1 Nov: Project locked: route planner → dispatch simulator on real map data.
- 2 Nov: CLion + bundled MinGW chosen (VS Code + old MinGW rejected). The project stays on D:, not in OneDrive.
- 14 Nov: Sir's brief read. Added: Rider/Driver/Admin users, fare formula, stacks/queues in both array and LL versions, circular LL, recursion, insertion sort, GitHub commit rules.
- 15 Nov: Documentation kept minimal: only fill sections as features actually get built.
- 15 Nov: Repo is public. Workflow = own branch → pull request → "Create a merge commit" (never squash). Git email must match GitHub email.
- 15 Nov: Folder layout `docs/` (committed) + `course/` (ignored).
- 15 Nov: `osmId` = `long long` (Windows `long` is 32-bit). Indices = `int` (`short` overflows on Karachi).
- 15 Nov: Two-pass file read (count → allocate → fill). Missing files must print an error, never fail silently.
- 19 Nov: **`std::cout` only, no `printf` / `.c_str()`** (matches CS112, easier to defend in the viva).

# RideSim: Team Guide (setup, Git, and fixes)

> Read this once before you touch the repo. Every problem here is one somebody would actually hit.
> Plan = `PROJECT.md` · Where we are = `PROGRESS.md` · How we work = this file.

Repo: **https://github.com/hamzi13/RideSim**

---

## 1. One-time setup on your laptop

1. **Install Git for Windows** (https://git-scm.com). Keep the defaults. Check it in a terminal:
   ```
   git --version
   ```
2. **Tell Git who you are.** Use the **same email as your GitHub account**, or your commits won't count as yours on GitHub (and sir checks that everyone has commits).
   ```
   git config --global user.name "Your Name"
   git config --global user.email "the-email-on-your-github@example.com"
   git config --global core.autocrlf true
   git config --global init.defaultBranch main
   ```
   (`autocrlf true` stops the Windows/Linux line-ending warnings from turning into fake "changes".)
3. **Accept the collaborator invite** Hamza sends (it comes by email, or check github.com/notifications). You can't push until you accept.
4. **Install CLion** and use its **bundled MinGW**: Settings → Build, Execution, Deployment → Toolchains → "MinGW (Bundled)". Do NOT use any old MinGW already on your PC (e.g. GCC 6.3). It breaks raylib.
5. **Log CLion into GitHub:** Settings → Version Control → GitHub → `+` → Log In via GitHub. That way pushing never asks for a password. (GitHub doesn't accept account passwords for Git anymore.)
6. **Clone the project:** CLion start screen → **Get from VCS** → paste the repo URL → pick a folder **outside OneDrive** (e.g. `D:\...\RideSim`) → Clone.
7. **Wait for the first CMake load.** It downloads and builds raylib, which takes a few minutes and needs internet.
8. **Fix the run config** (Run → Edit Configurations):
   - Target = **`ridesim`** (not `glfw`)
   - **Working directory = the project root folder.** Without this, `data/nodes.csv` won't be found and the map silently loads nothing.
9. **Disable PVS-Studio** if it pops up: Settings → Plugins → PVS-Studio → disable.
10. Press Run. You should see the RideSim window. ✅

---

## 2. What goes in the repo and what doesn't

**Committed:** `src/`, `data/*.csv`, `CMakeLists.txt`, `export_map.py`, `.gitignore`, `docs/` (PROJECT.md, PROGRESS.md, this file).

**Never committed** (`.gitignore` handles it):

| Ignored | Why |
|---|---|
| `cmake-build-*/` | Build output. Huge, and different on every laptop. |
| `.idea/` | Your personal CLion settings. Committing it causes endless conflicts. |
| `.PVS-Studio/` | Plugin junk |
| `cache/` | osmnx download cache (any folder named `cache`) |
| `course/` | Hamza's local folder: sir's brief, the doc template, old copies, PDFs. Drop course files there and they're ignored automatically. |
| `*.docx`, `~$*` | Word files and Word's temporary lock files. The real documentation lives in Hamza's OneDrive. |

⚠️ **The catch:** `.gitignore` only works on files Git isn't tracking yet. If something got committed once, ignoring it later does nothing. Untrack it (the files stay on your laptop):
```
git rm -r --cached .idea
git commit -m "Stop tracking .idea"
git push
```
Same for `cmake-build-debug`, or any file that shouldn't be there.

⚠️ **`.gitignore` rules:** one pattern per line, **no leading spaces**, and the file must sit in the project root.

---

## 3. The daily workflow (branches + pull requests)

**Rule: nobody works directly on `main`.** `main` should always build and run. Everyone works on their own branch, then merges through a Pull Request.

Branch names: `yourname/what-it-is`, e.g. `ali/hash-table`, `riyan/map-loader`.

### Starting a new piece of work
```
git checkout main
git pull                          # get everyone's latest work first
git checkout -b ali/hash-table    # create your branch and switch to it
```

### Saving work (do this often: small commits, not one giant one)
```
git status                        # see what changed
git add src/ds/HashTable.h        # add specific files (safer than "git add .")
git commit -m "Add hash table insert and lookup"
```

### Sending it to GitHub
```
git push -u origin ali/hash-table   # first push of a new branch
git push                            # every push after that
```

### Merging into main
1. On GitHub, click **Compare & pull request** → write what you did → Create.
2. Hamza (repo owner) or a teammate reviews and merges.
3. ⚠️ Merge with **"Create a merge commit"**, not "Squash and merge". Squash turns all your commits into one, so your commit history (which sir checks) disappears.

### After your PR is merged
```
git checkout main
git pull
git branch -d ali/hash-table      # delete the old local branch
```

### Your branch is old and main has moved on
```
git checkout ali/hash-table
git merge main                    # bring main's new work into your branch
```

### CLion equivalents (if you prefer clicking)
| Action | CLion |
|---|---|
| Commit | `Ctrl + K` |
| Push | `Ctrl + Shift + K` |
| Pull | `Ctrl + T` (Update Project) |
| Branches | bottom-right branch name, or Git → Branches |
| Terminal | `Alt + F12` (all the commands above work here) |

---

## 4. Commit rules (sir checks GitHub)

- **Everyone commits from their own account.** Never commit someone else's work for them.
- **Spread commits over days and weeks.** Commit whenever something small works. 30 commits on the last night looks terrible.
- **Message = what you did, starting with a verb:** `Add KD-tree build`, `Fix off-by-one in heap sift down`, `Load edges into adjacency list`. Not `update`, `asdf`, or `final final 2`.
- **Commit only code that compiles.** Comment out half-written stuff rather than pushing a broken build.
- **Pull before you start, push when you stop.**

---

## 5. "Help, Git broke": fixes

| Problem | Fix |
|---|---|
| Not sure what state you're in | `git status` and `git log --oneline --graph -10` |
| Push **rejected** ("fetch first" / "non-fast-forward") | Someone pushed before you. `git pull`, then `git push`. |
| Committed the wrong thing, **not pushed yet** | `git reset --soft HEAD~1` (undoes the commit and keeps your changes) |
| Typo in the last commit message, **not pushed yet** | `git commit --amend -m "Better message"` |
| Want to throw away your changes to one file | `git restore src/file.cpp` ⚠️ permanent |
| Started coding on `main` by accident (not committed) | `git checkout -b yourname/feature` (your changes come with you) |
| Committed `.idea` / build folder by mistake | See §2: `git rm -r --cached <folder>` |
| Commits on GitHub show the wrong person / no avatar | Your `user.email` doesn't match GitHub. Fix it with §1 step 2. Future commits will be right. |
| Push asks for a password | Do §1 step 5 (log CLion into GitHub), or let Git Credential Manager open the browser login |
| "Your local changes would be overwritten" on pull | Commit your work first (`git add` + `git commit`), then `git pull` |
| **Merge conflict** | Git → Resolve Conflicts in CLion → pick/merge the lines → then `git add <file>` and `git commit`. Ask the person whose code it is if you're unsure. |
| **Never** do this | `git push --force` on `main`. It can erase teammates' work. |

---

## 6. Build and run problems

| Problem | Fix |
|---|---|
| Map is empty / "file not found" for `data/nodes.csv` | Working directory isn't the project root (§1 step 8) |
| Run button runs `glfw` / nothing happens | Run config target must be `ridesim` |
| `cannot open output file ridesim.exe: Permission denied` | The program is still running. Close the RideSim window, then build again. |
| New `.cpp` file "undefined reference" errors | Add the `.cpp` to `add_executable(...)` in `CMakeLists.txt`, then **Reload CMake Project** (CLion usually offers it). |
| Template class gives linker errors | Templates (`MinHeap<T>`, `DynamicArray<T>`, ...) must be written **entirely in the `.h`**. No `.cpp` for them. |
| raylib errors / weird compiler errors | You're on the old MinGW. Switch to bundled (§1 step 4), then File → Reload CMake Project. |
| First CMake load fails | Needs internet (it downloads raylib from GitHub). Retry on a better connection. |
| Everything is weird after switching branches | Tools → CMake → Reset Cache and Reload Project |

---

## 7. Project code gotchas (save yourself a debugging night)

- **Use `std::cout` for output, never `printf` / `.c_str()`.** C++ style only, the way we learned it in CS112.
- **OSM IDs don't fit in `int`.** Always use `long long` for `osmId`.
- **Edges store array indices, not OSM IDs.** Convert ID → index once, at load time, through the hash table.
- **Every `new[]` needs a `delete[]`.** Every `new` needs a `delete`. Write the destructor at the same time as the constructor.
- **Our own data structures only.** STL containers (`std::vector`, `std::unordered_map`, `std::priority_queue`) are allowed **only** as benchmark baselines. `std::string`, `fstream`, `chrono`, `cmath`, `random` are fine.
- **Don't regenerate the map CSVs** unless it's been agreed. One person runs `export_map.py`. Everyone else uses the committed `data/` files.
- **`PROGRESS.md`:** pull before editing it, and keep the edit in its own small commit, so two people editing it at once doesn't turn into a conflict mess.
- **Documentation (.docx):** only ever edit the OneDrive copy (Hamza's link). Never commit a copy to the repo.

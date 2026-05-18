# MyGit — Mini Version Control System

> A simplified, Git-inspired version control system built from scratch in C++ that mimics the core internals of Git — SHA-1 hashing, zlib compression, blob/tree objects, staging, commits, and history traversal.

---

## Table of Contents

- [Problem Statement](#-problem-statement)
- [Architecture](#-architecture)
- [Tech Stack](#-tech-stack)
- [Project Structure](#-project-structure)
- [How to Run Locally](#-how-to-run-locally)
- [Commands Reference](#-commands-reference)

---

## Problem Statement

Most developers use Git daily without understanding what happens under the hood — how files are hashed, how commits are linked, or how tree objects represent directory snapshots.

**MyGit solves this by:**
- Reimplementing Git's core object model (blob, tree, commit) from scratch in C++
- Using real SHA-1 hashing and zlib compression — the same as actual Git
- Providing a hands-on, inspectable codebase to understand version control internals
- Running entirely as a local CLI tool with no external dependencies beyond the C++ standard library and zlib

---

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    User (CLI)                           │
│           ./mygit <command> [options]                   │
└────────────────────────┬────────────────────────────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────┐
│                    main.cpp                             │
│           Command dispatcher / argument parser          │
└────┬──────────┬──────────┬──────────┬──────────┬────────┘
     │          │          │          │          │
     ▼          ▼          ▼          ▼          ▼
┌─────────┐ ┌────────┐ ┌───────────┐ ┌───────┐ ┌──────────┐
│initRepo │ │catFile │ │writeTree  │ │  add  │ │  commit  │
│  .cpp   │ │  .cpp  │ │   .cpp    │ │Command│ │ Changes  │
│         │ │        │ │           │ │  .cpp │ │  .cpp    │
│ Creates │ │Decomp- │ │ Snapshots │ │       │ │          │
│ .mygit/ │ │resses  │ │ directory │ │Stages │ │ Creates  │
│ objects │ │& reads │ │ as tree   │ │files  │ │ commit   │
│ refs    │ │ objects│ │ objects   │ │to     │ │ objects  │
│ HEAD    │ │        │ │           │ │index  │ │          │
└─────────┘ └────────┘ └───────────┘ └───────┘ └──────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────┐
│                    utils.cpp / utils.h                  │
│   SHA-1 hashing · zlib compression · file I/O helpers  │
└─────────────────────────────────────────────────────────┘
                         │
                         ▼
┌─────────────────────────────────────────────────────────┐
│                .mygit/ (local repository)               │
│                                                         │
│  objects/    — blob, tree, commit objects (compressed)  │
│  refs/       — branch HEAD pointers                     │
│  logs/       — commit history                           │
│  HEAD        — points to current branch/commit          │
└─────────────────────────────────────────────────────────┘
```

---

## Tech Stack

| Component | Technology |
|-----------|-----------|
| Language | **C++17** |
| Hashing | **SHA-1** (custom implementation matching Git's object model) |
| Compression | **zlib** (`zlib1g-dev`) |
| Build System | **Make** (`Makefile`) |
| Platform | Linux / macOS (WSL supported on Windows) |

---

## Project Structure

```
Git_Bhautik/
│
├── main.cpp              # Entry point — command dispatcher
├── utils.cpp / utils.h   # SHA-1 hashing, zlib helpers, file utilities
├── initRepo.cpp          # init — creates .mygit/ directory structure
├── catFile.cpp           # cat-file — decompresses and reads objects
├── writeTree.cpp         # write-tree — snapshots directory as tree object
├── addCommand.cpp        # add — stages files to index
├── commitChanges.cpp     # commit — creates commit objects
├── log.cpp               # log — walks commit chain and prints history
├── checkout.cpp          # checkout — restores a previous commit state
├── Makefile              # Build configuration
└── .mygit/               # Local repository (created after `./mygit init`)
    ├── objects/          # Compressed blob / tree / commit objects
    ├── refs/             # Branch pointers
    ├── logs/             # Commit history
    └── HEAD              # Current branch reference
```

---

## How to Run Locally

### Prerequisites

- Linux or macOS (or WSL on Windows)
- `g++` with C++17 support
- `zlib` development library

```bash
sudo apt install zlib1g-dev
```

---

### Step 1 — Clone the repository

```bash
git clone https://github.com/your-username/Git_Bhautik.git
cd Git_Bhautik
```

---

### Step 2 — Build the project

```bash
make
```

This compiles all `.cpp` files and produces the `mygit` executable.

---

### Step 3 — Initialize a repository

```bash
./mygit init
```

Creates the `.mygit/` directory with `objects/`, `refs/`, `logs/`, and `HEAD`.

---

### Step 4 — Use it like Git

```bash
# Stage all files
./mygit add .

# Commit with a message
./mygit commit -m "Initial commit"

# View commit history
./mygit log

# Restore a previous commit
./mygit checkout <commit_sha>
```


---

## Commands Reference

| Command | Usage | Description |
|---------|-------|-------------|
| **init** | `./mygit init` | Initialize a new `.mygit/` repository |
| **hash-object** | `./mygit hash-object [-w] <file>` | Compute SHA-1 hash; `-w` also writes blob to objects |
| **cat-file** | `./mygit cat-file <flag> <sha>` | Read an object: `-p` content, `-s` size, `-t` type |
| **write-tree** | `./mygit write-tree` | Snapshot current directory as a tree object |
| **ls-tree** | `./mygit ls-tree [--name-only] <sha>` | List contents of a tree object |
| **add** | `./mygit add .` or `./mygit add <files>` | Stage files to the index |
| **commit** | `./mygit commit -m "message"` | Create a commit from staged files |
| **log** | `./mygit log` | Show commit history (newest first) |
| **checkout** | `./mygit checkout <sha>` | Restore working directory to a previous commit |

---

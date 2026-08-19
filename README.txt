# Versioned File System

An in-memory file store where every file keeps its full edit history as a tree
of versions. Writes are copy-on-write, gated on snapshots: a version stays
mutable and absorbs writes in place until a `SNAPSHOT` seals it, after which
the next write forks a child. Rolling back to a sealed version and writing
again therefore creates a **sibling branch**, so no version is ever
overwritten or lost.

Written for COL106 (Data Structures and Algorithms) at IIT Delhi. The
assignment forbade the STL's associative containers, so the hash map and the
heap are hand-rolled on top of `std::vector`.

## Quick start

```bash
chmod +x compile.sh
./compile.sh
./filesystem
```

Type commands and press Enter; Ctrl+D exits (Ctrl+Z then Enter on Windows).
Or feed it a script:

```bash
./filesystem < example.txt
```

Lines that are empty or start with `#` are ignored, which is what makes script
files readable.

## The core idea

Each version carries a `snap` timestamp. `snap == 0` means "not yet sealed",
and that one sentinel drives the whole design:

```
        v0  (root, sealed at creation)
         |
   INSERT "base"        -> v0 is sealed, so this forks v1
         |
        v1  "base"      -> v1 is unsealed, further writes mutate it in place
         |
   SNAPSHOT             -> v1 is now sealed
        / \
       /   \
      v2    v3          -> ROLLBACK to v1, then INSERT, attaches a sibling
"base-left" "base-right"
```

A linear undo stack cannot represent that shape. The clearest way to see the
gate is the version count: it does not increment on a write that lands on an
unsealed version.

```
CREATE t.txt
BIGGEST_TREES 1        -> 1 version
INSERT t.txt aaa
BIGGEST_TREES 1        -> 2 versions   (v0 was sealed, so this forked v1)
INSERT t.txt bbb
BIGGEST_TREES 1        -> 2 versions   (v1 is unsealed, mutated in place)
SNAPSHOT t.txt seal
INSERT t.txt ccc
BIGGEST_TREES 1        -> 3 versions   (v1 is sealed, so this forked v2)
```

## Commands

| Command | Effect |
|---|---|
| `CREATE <file>` | Creates a file with a sealed empty root version |
| `READ <file>` | Prints the text of the current version |
| `INSERT <file> <text>` | Appends text to the current version |
| `UPDATE <file> <text>` | Replaces the text of the current version |
| `SNAPSHOT <file> <message>` | Seals the current version with a message |
| `ROLLBACK <file> [id]` | Moves to version `id`, or to the parent if omitted |
| `HISTORY <file>` | Lists sealed versions, newest first |
| `RECENT FILES <n>` | The `n` most recently modified files |
| `BIGGEST_TREES <n>` | The `n` files with the most versions |

## Files

| File | Contents |
|---|---|
| `filesystem.cpp` | Command parsing, dispatch, and the entry point |
| `DataStructures.hpp` | `HashMap`, `MaxHeap`, `VersionNode`, and `File` (the copy-on-write logic) |
| `compile.sh` | Builds `filesystem` with `-std=c++17 -Wall -Wextra -O2` |

## Complexity

`N` = files, `V` = versions in a file, `S` = sealed versions, `C` = table
capacity (1013).

| Operation | Cost |
|---|---|
| `CREATE` | O(1) expected, plus O(log N) heap pushes |
| `READ` | O(1) expected |
| `ROLLBACK` | O(1) expected by id, O(1) to parent |
| `INSERT` / `UPDATE` / `SNAPSHOT` | O(len) plus a heap rebuild, see below |
| `HISTORY` | O(V) walk, O(S log S) drain |
| `RECENT FILES n` / `BIGGEST_TREES n` | O(n log N) plus a rebuild |

Lookup by version id is O(1) on average through the hash map, degrading toward
O(C) as the table fills, since linear probing has to walk the run.

## Known limitations

These are real and understood, not oversights:

- **The heaps are rebuilt on every mutation.** Both `recentFilesHeap` and
  `biggestTreesHeap` are keyed on values that change with each write, and
  neither supports an in-place key update, so `rebuildHeaps()` discards and
  refills them. That makes mutations O(N log N) and removes the asymptotic
  advantage the heaps were meant to provide. The fix is lazy deletion (push a
  fresh entry, skip stale ones on pop) or an indexed heap that sifts on key
  change.
- **The hash table is fixed at 1013 slots and never grows.** That caps the
  system at 1013 files and 1013 versions per file. `insert()` returns `false`
  when full, and `File::write` unlinks and frees the pending child rather than
  leaving an unreachable node behind, so the failure is clean rather than
  silent.
- **No structural sharing.** Each new version stores a full copy of the text,
  so memory is O(text x versions). A real version control system stores diffs.
- **Snapshot timestamps have one-second resolution,** so `HISTORY` ordering is
  arbitrary among versions sealed within the same second.
- **Everything is in memory.** Nothing is persisted between runs.
- **`INSERT` and `UPDATE` trim leading whitespace** from the content, since the
  parser skips separators before taking the rest of the line.
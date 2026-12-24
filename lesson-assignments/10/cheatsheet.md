# Lecture 10 Cheatsheet — Flags, Tasks & Teacher Q&A

---

# SEGMENT 1: RAW FLAGS & TASK QUICK-REFERENCE

## 1. `vsfs.py` (`file-implementation/`)

| Flag | Long Flag | Default | Purpose |
| :--- | :--- | :---: | :--- |
| `-h` | `--help` | — | Show help |
| `-s` | `--seed` | `0` | Random seed |
| `-i` | `--numInodes` | `8` | Total inodes in the FS (inode `0` = `/`) |
| `-d` | `--numData` | `8` | Total data blocks in the FS (block `0` = `/`'s dir block) |
| `-n` | `--numRequests` | `10` | Number of file system operations to simulate |
| `-r` | `--reverse` | `False` | Reverse mode: show **operations**, hide **states** |
| `-p` | `--printFinal` | `False` | Print final summary list of all files & directories |
| `-c` | `--compute` | `False` | Show BOTH operations and resulting states (answers) |

### How to Read a VSFS Dump (in 5 seconds)
```text
inode bitmap  11110000                                        # 1 = allocated, 0 = free (index 0..N-1)
inodes        [d a:0 r:3] [f a:1 r:1] [f a:-1 r:1] [d a:2 r:2] [] ...
data bitmap   11100000                                        # 1 = allocated, 0 = free (index 0..N-1)
data          [(.,0) (..,0) (y,1) (z,2) (f,3)] [u] [(.,3) (..,0)] [] ...
```
- **`[d a:0 r:3]`** = Type (`d` = directory, `f` = regular file), `a:` = data block # (`-1` = empty file; max 1 block per file), `r:` = reference/link count (`[]` = free).
- **Directory data block:** list of `(name, inum)` pairs. Root `/` is ALWAYS inode `0`, block `0`.
- **File data block:** single character `[u]` (or `[]` if free).
- **Ref counts (`r:`):**
  - Regular file: `r =` number of directory entries (hard links) pointing to it (starts at `1`).
  - Directory: `r = 2 + (# of subdirectories inside it)` (1 from parent's entry + 1 from its own `.` + 1 for every child dir's `..`).

### Operation Cheat-Table (What Changes on Disk?)

| Operation | Inode Bitmap / Inodes | Data Bitmap / Data | Parent Dir |
| :--- | :--- | :--- | :--- |
| **`creat("/x")`** | Alloc **lowest free** inode → `[f a:-1 r:1]` | **None!** (empty file) | Adds `(x, inum)` *(parent `r` unchanged)* |
| **`open/write/close`** | Sets `a:blk` on existing file inode | Alloc **lowest free** data block → `[char]` | Unchanged |
| **`mkdir("/d")`** | Alloc **lowest free** inode → `[d a:blk r:2]` | Alloc **lowest free** data block → `[(.,inum) (..,parent)]` | Adds `(d, inum)` AND **`parent r++`** |
| **`link("/a","/b")`** | **0 new inodes**; target **`r++`** | **0 new data blocks** | Adds `(b, target_inum)` *(parent `r` unchanged)* |
| **`unlink("/x")`** | If `r > 1`: `r--`. If `r == 1`: **free inode** (`[]`, ibit=`0`) | If `r == 1` & `a != -1`: **free data block** (`[]`, dbit=`0`) | Removes `(x, inum)` |

- **Watch out (`close` vs `unlink`):** `close()` does **NOT** delete/remove a file (it only closes your open file descriptor handle). **`unlink()`** is what deletes a file (when `r` drops to `0`)!
- **Simulator quirk (`vsfs.py`):** Always allocates the **lowest free index** (`0, 1, 2...` linear scan) for both inodes and data blocks, AND exits immediately if free inodes or free data blocks hit `0`!

---

## 2. `fsck.py` (`file-journaling/`)

| Flag | Long Flag | Default | Purpose |
| :--- | :--- | :---: | :--- |
| `-h` | `--help` | — | Show help |
| `-s` | `--seed` | `0` | Random seed for generating the **file system** |
| `-S` | `--seedCorrupt` | `0` | Random seed for picking the **corruption** *(watch lowercase `-s` vs UPPERCASE `-S`!)* |
| `-i` | `--numInodes` | `16` | Total inodes |
| `-d` | `--numData` | `16` | Total data blocks |
| `-n` | `--numRequests` | `15` | Number of FS ops before corrupting |
| `-p` | `--printFinal` | `False` | Print the clean (pre-corruption) list of files & dirs |
| `-w` | `--whichCorrupt` | `-1` | Force a specific corruption type `0..11` (`-1` = random from `-S`) |
| `-c` | `--compute` | `False` | Print initial clean state + exact `CORRUPTION::...` answer |
| `-D` | `--dontCorrupt` | `False` | Disable corruption (practice reading a clean FS) |

### 6-Step `fsck` Corruption-Hunting Checklist (Run This in Your Head!)
1. **Inode Bitmap vs. Inodes:** Does every `1` in `inode bitmap` have a `[...]` inode, and every `0` have `[]`?
2. **Data Bitmap vs. Data & Pointers:** Does every `1` in `data bitmap` match a non-empty block pointed to by an inode (and every `0` match `[]`)?
3. **Directory Tree Walk (start at inode `0`, block `0`):**
   - Check every `(name, inum)`: does `inum` point to an **allocated** inode?
   - Check every directory's **`.`** (must equal its own inum) and **`..`** (must equal its parent's inum). Any duplicate filenames?
4. **Type Match (`f` vs `d`):** Does every `[d ...]` inode point to a `[(.,...) (..,...)]` block, and every `[f ...]` point to `-1` or `[char]`?
5. **Reference Counts (`r:`):**
   - For each **file** inode: count how many dir entries point to it → must equal `r:`.
   - For each **dir** inode: `2 + (# of child subdirs)` → must equal `r:`.
6. **Orphans:** Is any allocated `[...]` inode NOT reachable from `/`?

### All 12 Corruption Types in `fsck.py` (`-w 0..11`)
- **`0`**: Data bitmap bit flipped | **`1`**: Inode bitmap bit flipped
- **`2` / `8`**: File (`2`) or dir (`8`) inode `r:` incremented/decremented
- **`3` / `9`**: Orphan inode created (`[f/d a:-1 r:1]` while bitmap = `0` & unlinked)
- **`4` / `10`**: File (`4`) or dir (`10`) inode `a:` pointed to a dead/free block
- **`5` / `11`**: File type flipped `f → d` (`5`), or dir type flipped `d → f` (`11`) *(Script bug: line 587 prints `"was type file, now dir"` for BOTH `5` and `11`!)*
- **`6`**: Dir entry `(name, inum)` changed to point to an **unallocated inode**
- **`7`**: Dir entry `(name, inum)` renamed to a **different name** *(undetectable if a regular file is renamed to another unused name; detectable if `.`/`..` is corrupted or creates a duplicate name!)*

### Quick Task Commands (`Lecture10`)
```powershell
# vsfs.py (run inside file-implementation/)
python vsfs.py -s 17 -c              # check inferred ops
python vsfs.py -s 21 -r -c           # check predicted states
python vsfs.py -d 2 -n 100 -c -p     # tiny data blocks test
python vsfs.py -i 2 -n 100 -c -p     # tiny inodes test

# fsck.py (run inside file-journaling/)
python fsck.py -D -s 1 -p            # clean FS + verify file list
python fsck.py -S 1 -c               # see corruption answer
python fsck.py -w 5 -c               # force specific corruption type (0..11)
```

---
---

# SEGMENT 2: ADDITIONAL INFO — WHAT THE TEACHER COULD ASK (ORAL DEFENSE / REAL-OS MECHANICS)

> Professors love pivoting from `vsfs.py` / `fsck.py` to **how a real OS kernel, permissions, block drivers, caches, and journaling/ext4 actually work**.

---

## A. Permissions, Privileges, Syscalls & Drivers

### 1. Do user programs need raw disk or device-driver permissions to call `creat()`, `write()`, `mkdir()`, or `unlink()`?
- **NO!** User programs run in **User Mode (Ring 3)** and never touch the disk or block driver directly.
- They invoke **system calls** (trapping into **Kernel Mode / Ring 0**).
- Inside the kernel, the **VFS (Virtual File System)** and the specific FS driver (e.g., ext4):
  1. Walk the path and check **file/directory permission bits** stored in the **inodes** (`rwx`, UID/GID).
  2. Update in-memory kernel caches (Page Cache / Buffer Cache) and issue disk reads/writes through the **kernel block device driver** + **DMA**.

### 2. Classic Professor Trap: To delete a file (`unlink("/dir/foo")`), what permission do you need — write permission on `foo`, or write permission on `/dir`?
- **Write + Execute (`w` + `x`) permission on the PARENT directory (`/dir`)!**
- You do **NOT** need write permission on `foo` itself!
- **Why?** `unlink()` modifies the **parent directory's data block** (removing the `(foo, inum)` entry) — it does NOT edit `foo`'s file contents! *(Same for `creat()`, `mkdir()`, and `link()`: they all modify the parent directory, so they check `wx` on the parent directory. Note: the **sticky bit** on `/tmp` adds an extra restriction so only the file owner or root can delete files inside `/tmp`.)*

### 3. Why does running `fsck` require root/superuser privileges AND an unmounted (or read-only) file system?
- **Root / raw device privilege:** `fsck` bypasses the normal file system layer and reads/writes **raw disk blocks** directly on the block device (`/dev/sda1`, etc.), which only root/privileged disk group can access.
- **Must be unmounted (or read-only):** If the FS is mounted read-write, the kernel's **buffer/page cache** holds dirty metadata in RAM and keeps modifying disk underneath `fsck` — running `fsck` live creates race conditions that will **destroy** the file system!

---

## B. File System Implementation (`vsfs` vs. Real FS like ext2/ext4)

### 4. What crucial on-disk structure is missing from `vsfs.py`?
- **The Superblock!** (Typically stored in block 0, with **multiple backup copies** spread across the disk.)
- Stores file-system-wide metadata: **magic number** (FS type: ext4, XFS, etc.), block size (e.g., 4 KB), total inodes, total data blocks, and where the inode bitmap, data bitmap, inode table, and root inode start. Without the superblock, the OS cannot even mount the disk!

### 5. Why does a brand-new empty directory have link count `r:2` — and why can't you create hard links to directories?
- **`r:2`:** One link comes from the **parent directory** pointing to it `(dir, inum)`, and the second comes from its own **`.`** self-entry! Every child subdirectory inside it adds a **`..`** entry pointing back up, increasing `r` by `+1`.
- **No hard links to directories:** Allowing hard links to directories would turn the directory **tree** into a **graph with cycles**! That breaks recursive tools (`find`, `rm -r`, `du`), breaks `fsck` tree traversal, and breaks reference counting (a disconnected cycle keeps `r >= 1` forever → permanent **memory/disk leak**!).

### 6. Hard Link vs. Soft (Symbolic) Link
- **Hard link (`link`):** Just another `(name, same_inum)` entry pointing to the **exact same inode** (`r++`). Cannot span different filesystems/partitions; cannot link directories; file data survives until **all** hard links are unlinked (`r == 0`).
- **Symbolic / Soft link (`symlink` / `ln -s`):** Creates a **separate new inode** (`type = l`) whose data stores the **target path string** (e.g., `"/a/b"`). Can cross filesystems and link directories, **but** if the target is deleted, the symlink becomes a **dangling pointer**!

### 7. What happens if a process calls `unlink()` on a file while another process still has it `open()`?
- The directory entry is removed immediately (so no new process can open it by name) and `r` drops to `0`, **BUT** the kernel does **NOT** free the inode or data blocks until **both `r == 0` AND all open file descriptors are closed**!
- *(Used all the time for secure temporary files — if the program crashes, the OS closes the FD and auto-deletes the file!)*

### 8. How do real file systems store multi-GB files when `vsfs.py` only has ONE `a:` pointer?
- **Multi-level Index (ext2/ext3):** Each inode holds e.g. **12 Direct pointers** (fast for small files — most files are tiny!), plus **Single Indirect** (pointer to a block of pointers), **Double Indirect**, and **Triple Indirect** pointers.
- **Extents (ext4, XFS, Btrfs):** Instead of storing thousands of individual block pointers for large contiguous files, store `(start_block, length)` pairs — huge metadata savings and better sequential disk performance!

### 9. Why does a simple `open("/a/b/c") + read()` or `creat()` cause SO many disk I/Os, and how do real OSes make it fast?
- Without caching, `open("/a/b/c")` has to read: `/` inode → `/` data → `a` inode → `a` data → `b` inode → `b` data → `c` inode (7 reads before reading 1 byte of `c`!).
- **Real OS speedups:**
  - **Page Cache / Buffer Cache (RAM):** Caches recently read/written disk blocks and inodes in RAM.
  - **Dentry Cache (`dcache`):** Caches path-to-inode lookups (`/a/b/c → inum`).
  - **Write Buffering (Delayed Writes):** Kernel buffers writes in RAM for ~5–30 seconds, coalescing/batching multiple writes (or canceling writes to short-lived temp files!) before flushing to disk. *(Trade-off: losing power before flush causes crash consistency hazards unless you call `fsync()`!)*

---

## C. Crash Consistency: `fsck` vs. Journaling vs. Copy-on-Write

### 10. Why do power crashes corrupt file systems in the first place? (The 3-Write Append Problem)
Appending a new block to a file requires updating **3 separate disk structures**: **Inode (`I`)**, **Data Bitmap (`B`)**, and **Data Block (`D`)**. Disks only guarantee **single-sector atomic writes** — NOT multi-block atomicity! If power dies partway through:

| What Hit Disk Before Crash | Result / Problem |
| :--- | :--- |
| **`D` only** | Consistent! Data is never pointed to (update is simply lost). |
| **`I` only** | **DANGER:** Inode points to uninitialized **garbage** AND bitmap says block is free (will be handed to another file!). |
| **`B` only** | **Space leak:** Block marked used forever, belongs to no file. |
| **`I` + `B` (no `D`)** | Metadata looks consistent to `fsck`, **BUT file reads garbage data!** |
| **`I` + `D` (no `B`)** | Data is valid, **BUT bitmap disagrees** (next allocation could overwrite this file's block!). |
| **`B` + `D` (no `I`)** | **Space leak:** Bitmap marks block allocated, but no inode points to it. |

### 11. What does `fsck` do, and why is `fsck` NOT enough on modern systems?
- **What `fsck` checks:** Superblock sanity, bitmaps vs. actual allocated inodes/blocks, inode field validity, exact `refCnt` match, duplicate block pointers (2 inodes pointing to same block), bad/out-of-range pointers, directory `.` / `..` & cycles, and **orphan inodes** (re-attached into `/lost+found`).
- **Why it's too slow:** `fsck` has to scan the **entire file system** ($O(\text{disk size})$). On a multi-TB drive, scanning takes **hours** just to repair a crash that only touched 3 blocks!

### 12. How does Journaling (Write-Ahead Logging — WAL) fix this?
Instead of scanning the whole disk, write a note describing the update into a small, fixed-size sequential **Journal (Log)** first:
1. **Journal Write:** Write `TxB` (Transaction Begin) + updated blocks into the journal.
2. **Wait / Flush** → **Journal Commit:** Write `TxE` (Transaction End) block (atomic single-sector write).
3. **Checkpoint:** Write the actual updates to their real home locations on disk.
4. **Free:** Mark transaction complete in the journal superblock (circular buffer).
- **Crash recovery:** On reboot, only scan the tiny journal (seconds, not hours!):
  - Transaction has **`TxE` (committed)** → **replay** it to home locations (**redo logging** — idempotent!).
  - No `TxE` → **ignore** it (incomplete transaction).

### 13. Data Journaling vs. Metadata (Ordered) Journaling (Linux `ext4` default!)
- **Data Journaling:** Logs **both metadata AND user data** to the journal, then checkpoints both → safest, **but writes all data TWICE** (cuts write bandwidth in half!).
- **Metadata / Ordered Journaling (ext4 default):**
  1. Write **Data block (`D`)** directly to its home location **FIRST** and wait for it to finish.
  2. Write **ONLY metadata (`I`, `B`)** to the journal + commit `TxE`.
  3. Checkpoint metadata to home locations.
  - **Why write Data FIRST?** So committed metadata can **never** point to unwritten garbage! (And you only write user data once!)
  - **Reuse/Revoke gotcha:** If a block used to hold *directory metadata* (logged in journal), gets deleted, and is immediately reused for *user file data* before checkpointing, replaying the old journal could overwrite the new file data! **Fix:** ext3/ext4 write a **Revoke record** to the journal saying "do not replay older entries for block X."

### 14. Wait — what about Disk Write Reordering & Volatile Drive Caches?
- Real HDDs/SSDs have RAM write caches and **reorder writes** for performance!
- If the OS sends `TxB + metadata + TxE` all at once, the drive might write **`TxE` first**, then lose power → on reboot, recovery sees `TxE` and replays **garbage**!
- **Real OS fix:** Issue explicit **disk flush / write barriers** (SATA `FLUSH CACHE` / NVMe `FUA` / `fsync`) between step 1 (`TxB + payload`) and step 2 (`TxE`), OR add a **Transaction Checksum** inside `TxB`/`TxE` (Linux ext4 **journal checksums** — lets OS write everything in 1 round trip and detect incomplete commits!).

### 15. Alternative to Journaling: Copy-on-Write (CoW) (ZFS, Btrfs)
- **Never overwrite live blocks in place!** Write new data blocks + new copies of parent metadata/inodes into **free blocks**, flush them, and finally atomically flip a **single root pointer (uberblock)**.
- Bonus: makes **snapshots** nearly free!

### 16. What corruptions can `fsck` NEVER detect? (Ties directly to `fsck.py` Q4!)
- `fsck` only checks **structural consistency** — it cannot know what filenames or file contents *should* be!
- If a regular file's name silently changes (`(m,13) → (q,13)` with no duplicate) or a byte inside a data block flips (`[z] → [x]`, i.e., **bit rot**), the FS is 100% structurally valid — **`fsck` sees nothing wrong**.
- Detecting silent data/metadata corruption requires **end-to-end checksums** (e.g., ZFS, Btrfs).

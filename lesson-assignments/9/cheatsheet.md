# Lecture 9 Cheatsheet — Flags, Tasks & Teacher Q&A

---

# SEGMENT 1: RAW FLAGS & TASK QUICK-REFERENCE

## 1. `paging-linear-translate.py` (`vm-paging/`)

| Flag | Long Flag | Default | Purpose |
| :--- | :--- | :---: | :--- |
| `-h` | `--help` | — | Show help |
| `-s` | `--seed` | `0` | Random seed (changes page table + VA trace) |
| `-a` | `--asize` | `16k` | Virtual address space size (`16`, `64k`, `32m`, `< 1g`, power of 2) |
| `-p` | `--physmem` | `64k` | Physical memory size (`> asize`, `< 1g`, multiple of `-P`) |
| `-P` | `--pagesize` | `4k` | Page size (power of 2, divides `-a` & `-p`) |
| `-n` | `--numaddrs` | `5` | Number of random VAs to generate (`-n 0` = print PT only) |
| `-u` | `--used` | `50` | % of virtual pages valid/allocated (`0`..`100`) |
| `-A` | `--addresses` | `-1` | Comma-separated decimal VAs to translate (`-1` = random; *undocumented in README*) |
| `-v` | — | `False` | Verbose: print `[VPN]` index next to each PTE |
| `-c` | — | `False` | Compute & print answers (PA or Invalid) |

### Task Formulas & Bit Math (`vm-paging`)
$$\text{Page Table Entries (PTEs)} = \frac{\text{Address Space } (-a)}{\text{Page Size } (-P)} \qquad (\uparrow -a \Rightarrow \uparrow \text{PTEs}, \quad \uparrow -P \Rightarrow \downarrow \text{PTEs})$$

```text
# of PTEs    = asize (-a) / pagesize (-P)    (bigger -P = bigger slices = fewer entries)
PT Size      = (# of PTEs) * 4 bytes         (32-bit PTEs in simulator)
VA bits      = log2(asize)
Offset bits  = log2(pagesize)        |  Offset mask = pagesize - 1  (e.g. 4k -> 0xfff, 1k -> 0x3ff, 1m -> 0xfffff)
VPN bits     = VA bits - Offset bits
PTE format   = 0x8xxxxxxx -> VALID (bit 31 = 1), PFN = PTE & 0x7fffffff
               0x00000000 -> INVALID (segfault)
Translation:
  VPN    = VA >> offset_bits         (or VA // pagesize)
  Offset = VA & offset_mask          (or VA % pagesize)
  PA     = (PFN << offset_bits) | Offset   (or PFN * pagesize + Offset)
```

### 3-Step Hand-Solve Shortcut (No Binary Needed)
1. **Split decimal VA by `page_size`** (e.g. `1k = 1024`): `VPN = VA // page_size`, `Offset = VA % page_size`.
2. **Check `PageTable[VPN]`:**
   - `0x00000000` (starts with `0`) → **`Invalid`** (done!).
   - `0x8xxxxxxx` (starts with `8`) → **Valid!** Drop the `8` and convert the hex tail to decimal = `PFN`.
3. **Compute PA:** `PA = (PFN * page_size) + Offset` (convert to hex if needed).

*Quick example (`-P 1k`, `VA = 11206` / `0x2bc6`, `[10] = 0x80000013`):*
- `VPN = 11206 // 1024 = 10`, `Offset = 11206 % 1024 = 966`
- `[10]` starts with `8` → Valid, `PFN = 0x13 = 19`
- `PA = (19 * 1024) + 966 = 20422` (`0x4fc6`)

### Quick Task Commands (`vm-paging`)
```powershell
# PT size growth (double -a -> 2x PTEs; double -P -> 0.5x PTEs)
python vm-paging/paging-linear-translate.py -P 1k -a 1m -p 512m -v -n 0

# Allocation % sweep (-u 0, 25, 50, 75, 100)
python vm-paging/paging-linear-translate.py -P 1k -a 16k -p 32k -v -u 50 -c

# Custom decimal VA test
python vm-paging/paging-linear-translate.py -P 4k -a 16k -p 64k -v -A 12841,4969 -c

# Trigger simulator hard limits
python vm-paging/paging-linear-translate.py -P 4k -a 64k -p 32k   # Err: physmem must be > asize
python vm-paging/paging-linear-translate.py -P 4k -a 16k -p 1g    # Err: must be < 1 GB
python vm-paging/paging-linear-translate.py -P 4k -a 12k -p 64k   # Err: asize must be power of 2
```

---

## 2. `paging-policy.py` (`vm-beyondphys-policy/`)

| Flag | Long Flag | Default | Purpose |
| :--- | :--- | :---: | :--- |
| `-h` | `--help` | — | Show help |
| `-a` | `--addresses` | `-1` | Comma-separated page trace (`-1` = random generate) |
| `-f` | `--addressfile` | `""` | File with 1 integer VPN per line (overrides `-a`) |
| `-n` | `--numaddrs` | `10` | # of random addresses to generate (when `-a -1`) |
| `-p` | `--policy` | `FIFO` | Policy: `FIFO`, `LRU`, `MRU`, `OPT`, `UNOPT`, `RAND`, `CLOCK` |
| `-b` | `--clockbits` | `2` | Max counter value per page for `CLOCK` policy |
| `-C` | `--cachesize` | `3` | Page cache capacity (in pages) |
| `-m` | `--maxpage` | `10` | Max page # (`0..m-1`) for random generation |
| `-s` | `--seed` | `0` | Random number seed |
| `-N` | `--notrace` | `False` | Suppress per-access lines; print only `FINALSTATS` |
| `-c` | `--compute` | `False` | Compute answers (hits, misses, hitrate) |

### Policy Cheat-Sheet
- **`FIFO`**: Evict oldest inserted (`FirstIn`). Ignores hits. Suffers from **Belady's Anomaly**.
- **`LRU`**: Evict Least Recently Used. On HIT, move page to `MRU` end. No Belady's Anomaly.
- **`MRU`**: Evict Most Recently Used. On HIT, move page to `MRU` end; on MISS, pop `MRU` end. *(Works in code even though missing from `--help`; README says `LFU` by mistake — `LFU` is NOT implemented!)*
- **`OPT`**: Belady's Optimal (clairvoyant). Evict page used **farthest in the future** (or never again). Upper bound.
- **`UNOPT`**: Pessimal. Evict page used **soonest in the future**. Lower bound.
- **`RAND`**: Evict random page in cache.
- **`CLOCK`**: Approximates LRU. *(Simulator quirk: scans **random** pages, decrements `ref[page]` until `0`, evicts; on access increments `ref[n]` up to `-b`.)*

### Quick Task Commands (`vm-beyondphys-policy`)
```powershell
# Random trace check (Q1)
python vm-beyondphys-policy/paging-policy.py -s 0 -n 10 -p LRU -c

# Worst-case streams for C=5 (0% hit rate; +1 page -> C=6 fixes all 3!)
python vm-beyondphys-policy/paging-policy.py -C 5 -p FIFO -a 0,1,2,3,4,5,0,1,2,3,4,5 -c
python vm-beyondphys-policy/paging-policy.py -C 5 -p LRU  -a 0,1,2,3,4,5,0,1,2,3,4,5 -c
python vm-beyondphys-policy/paging-policy.py -C 5 -p MRU  -a 0,1,2,3,4,5,4,5,4,5,4,5 -c

# Belady's Anomaly (FIFO: C=3 -> 9 misses; C=4 -> 10 misses!)
python vm-beyondphys-policy/paging-policy.py -C 3 -p FIFO -a 1,2,3,4,1,2,5,1,2,3,4,5 -c
python vm-beyondphys-policy/paging-policy.py -C 4 -p FIFO -a 1,2,3,4,1,2,5,1,2,3,4,5 -c

# Fast summary on file trace (no per-line trace)
python vm-beyondphys-policy/paging-policy.py -f trace.txt -p CLOCK -b 4 -C 20 -c -N

# Valgrind VPN extraction (Linux/WSL, 4 KB pages = 12-bit offset)
# vpn = (int(addr_hex, 16) & ~0xfff) >> 12
```

---
---

# SEGMENT 2: ADDITIONAL INFO — WHAT THE TEACHER COULD ASK (ORAL DEFENSE / REAL-OS MECHANICS)

> Professors in OS courses frequently jump from the toy simulator to **how real hardware (CPU/MMU), privileges (Ring 0 vs Ring 3), device drivers, traps, and the OS kernel actually work**. Below are the highest-yield questions and crisp answers.

---

## A. Permissions, Privileges, Traps & Device Drivers

### 1. When a page fault happens and the OS reads/writes a page from/to disk (e.g., under FIFO, LRU, or CLOCK), does the user process need disk permissions or device driver permissions?
- **NO!** Swapping / demand paging is **100% transparent** to the user process.
- User processes run in **User Mode (Ring 3)** and are **never** given raw disk or device driver permissions (that would be a catastrophic security hole — any process could read other users' files or kernel memory).
- Instead, when the MMU sees `Present = 0` in the PTE:
  1. Hardware raises a **Page Fault exception (`#PF`)**, switching the CPU to **Kernel Mode (Ring 0)** and jumping to the OS page-fault trap handler.
  2. The **OS kernel** (which already holds full Ring 0 privilege) invokes the **kernel-mode storage/block device driver** to issue the disk I/O (via privileged I/O instructions / MMIO + **DMA**).
  3. The OS puts the faulting process into the **Blocked/Waiting** state and schedules another process on the CPU.
  4. When the disk finishes transferring the page into RAM via DMA, the disk controller raises a **hardware interrupt**.
  5. The OS interrupt handler updates the PTE (`Present = 1`, sets `PFN`), marks the process **Ready**, and when scheduled again, the CPU **restarts the exact faulting instruction** back in Ring 3.

### 2. Who performs normal virtual-to-physical address translation — the OS or the hardware? Does every memory access require kernel mode?
- **Hardware (the MMU — Memory Management Unit)** performs translation on every memory access, directly in **User Mode (Ring 3)** — **no trap and no OS involvement** on normal valid hits!
- The MMU reads the **Page Table Base Register (PTBR, e.g., `CR3` on x86)** to locate the current process's page table in physical RAM (and checks the **TLB** first).
- The OS only gets involved when:
  - Setting up/modifying page tables (`fork`, `exec`, `mmap`, `brk`/`sbrk`)
  - Context switching (updating `CR3`)
  - Handling a **trap/exception** (Page Fault `#PF`, invalid address, or protection violation).

### 3. Who is allowed to modify the Page Table or the `CR3` (PTBR) register?
- **ONLY the OS kernel in privileged mode (Ring 0).**
- Writing to `CR3` is a **privileged CPU instruction** (attempting it in Ring 3 triggers a General Protection Fault `#GP`).
- Page tables themselves live in **kernel-only physical memory** (`U/S = 0` — Supervisor bit set), so user processes cannot edit their own PTEs to point at another process's frames or disable read-only protections.

### 4. What is the difference between a Valid bit = 0 fault, a Present bit = 0 fault, and a Protection fault?
All three trigger a hardware **Page Fault (`#PF`)** into the kernel, where the OS inspects the faulting address (e.g., `CR2` register on x86) and its metadata:
1. **Invalid address (`Valid = 0` / unmapped VA):** Address is not part of the process's legal address space → OS delivers **`SIGSEGV` (Segmentation Fault)** and terminates the process.
2. **Valid but not in RAM (`Valid = 1`, `Present = 0`):** Page is legally allocated (either on swap disk, backed by a file, or demand-zeroed) → OS fetches/allocates a physical frame, loads it, updates PTE (`P = 1`), and **restarts the instruction**. *(Major page fault if disk I/O is needed; Minor/soft page fault if already in RAM/page cache or zero-page!)*
3. **Protection violation (`R/W = 0` write, `U/S = 0` kernel page from Ring 3, or `NX = 1` execute):**
   - Usually triggers **`SIGSEGV`**, **EXCEPT** when it's an intentional OS trick like **Copy-on-Write (CoW)** after `fork()`: the OS marks shared pages read-only, traps on the first write, copies the page to a new frame, marks it writable, and resumes!

---

## B. Paging & Linear Page Tables — Real-World Details

### 5. What bits exist in a REAL x86/RISC-V Page Table Entry (PTE) compared to the simulator?
The simulator only shows `Valid (1 bit) + PFN`. A real hardware PTE contains:
- **`P` (Present):** Is this page in physical RAM (`1`) or on disk/unmapped (`0`)? *(When `P=0`, the OS can reuse the remaining PTE bits to store the **swap-space disk address**!)*
- **`R/W` (Read/Write):** `0` = read-only, `1` = read/write.
- **`U/S` (User/Supervisor):** `0` = kernel-only, `1` = user-mode accessible.
- **`NX` / `XD` (No-Execute):** Prevents executing data pages (stack/heap) — critical security defense against buffer-overflow exploits!
- **`A` (Accessed / Reference bit):** Automatically set to `1` by hardware MMU on any read/write; cleared to `0` by the OS (used by the **Clock** replacement algorithm!).
- **`D` (Dirty / Modified bit):** Automatically set to `1` by hardware MMU when the page is **written to** (tells OS whether the page must be written back to disk upon eviction!).
- **`PWT` / `PCD`:** Hardware caching policy bits (e.g., disable CPU cache for Memory-Mapped I/O device registers!).
- **`PFN`:** Physical Frame Number.

### 6. Where are page tables stored, and why does naive paging cut memory speed in HALF?
- Stored in **physical RAM** (one per process), NOT on the CPU — they are megabytes in size and wouldn't fit on-chip.
- Without a TLB, **every single memory instruction takes 2 physical RAM accesses**:
  1. Read PTE at `PTBR + (VPN * sizeof(PTE))`
  2. Read/write actual data at `(PFN << offset_bits) | offset`
- **Fix:** The **TLB (Translation Lookaside Buffer)** — a tiny, ultra-fast hardware cache inside the MMU storing recent `VPN -> PFN` mappings (~99%+ hit rate).
- **Context-switch catch:** Switching processes changes address spaces! Either the OS **flushes the TLB** on context switch (expensive cold misses) OR modern CPUs tag TLB entries with an **ASID / PCID** (Address Space / Process-Context ID) so multiple processes share the TLB safely.

### 7. Why don't real OSes use single-level Linear Page Tables?
- **Memory waste!** Example (32-bit VA, 4 KB pages, 4-byte PTE):
  - $2^{32} / 2^{12} = 2^{20}$ entries $\times 4\text{ B} =$ **4 MB per process**, even for a tiny "Hello World" process! 100 processes = **400 MB wasted** on mostly empty entries.
  - On 64-bit systems (48-bit VA), a single linear table would need **512 GB per process** — completely impossible!
- **Real solutions:**
  1. **Multi-level (Hierarchical) Page Tables** (e.g., x86-64 uses 4-level or 5-level trees): unallocated chunks of the address space don't allocate lower-level tables at all! *(Trade-off: TLB miss requires walking 4 memory levels instead of 1!)*
  2. **Hybrid Paging + Segmentation:** Only allocate page tables within valid segment bounds (code/heap/stack).
  3. **Inverted Page Tables:** One single system-wide table with 1 entry per *physical frame* (not per virtual page), searched via a hash table on `(PID, VPN)`.
  4. **Huge Pages (Superpages):** 2 MB / 1 GB pages reduce table depth and dramatically expand **TLB reach**.

### 8. Internal vs. External Fragmentation in Paging
- **External Fragmentation = ZERO** (any free physical frame can hold any virtual page; no contiguous physical memory needed).
- **Internal Fragmentation = YES** (unused bytes inside the last page of each region; averages **$\frac{1}{2}$ page per segment/allocation**).
- Larger pages → smaller page tables & fewer TLB misses, **but** worse internal fragmentation and slower disk swap I/O.

### 9. Does a user process ever know its Physical Frame Number (PFN)?
- **No** (except privileged root tools inspecting `/proc/<pid>/pagemap` in Linux). Hiding PFNs enforces **memory isolation**, enables transparent **swapping/migration/compaction**, and prevents side-channel / DMA attacks.

---

## C. Page Replacement & Swapping — Real-World Details

### 10. Why can't a real OS implement exact LRU?
- True LRU requires updating a timestamp or moving a node in a linked list on **every single memory read/write** (~100 ns per RAM access, ~1 ns per L1 cache hit).
- Doing this in OS software is impossible (trapping on every instruction would slow execution by 1,000×+), and doing it across millions of frames in hardware is too expensive/complex.
- **Real OS solution:** Hardware sets a single **Accessed (`A`) bit** in the PTE automatically on every access. The OS runs the **Clock (Second-Chance) algorithm** (or Linux's **Active/Inactive two-list Clock approximation**), sweeping pages only when free memory runs low!

### 11. Why does the Dirty (`D`) bit matter so much for replacement policies?
- **Clean page (`D = 0`):** Unmodified since loaded from disk (e.g., code pages or read-only file pages). Evicting it costs **0 disk writes** — just overwrite the frame!
- **Dirty page (`D = 1`):** Modified in RAM. Evicting it requires **writing it back to swap/disk first**, then reading the new page in = **2 disk I/Os instead of 1**!
- **Enhanced Clock (Second-Chance with `(A, D)` bits)** prefers evicting in priority order:
  1. `(A=0, D=0)` — not recently used, clean (**best victim!**)
  2. `(A=0, D=1)` — not recently used, dirty (needs write-back)
  3. `(A=1, D=0)` — recently used, clean
  4. `(A=1, D=1)` — recently used, dirty (**worst victim**)

### 12. Why does Belady's Anomaly happen in FIFO, and why can't it happen in LRU or OPT?
- **Belady's Anomaly:** Adding more physical frames causes *more* page faults (e.g., `1,2,3,4,1,2,5,1,2,3,4,5` under FIFO: `C=3` → 9 misses, `C=4` → 10 misses).
- **Stack (Inclusion) Property:** An algorithm avoids Belady's anomaly iff for every point in time, the set of pages in a cache of size $N$ is always a subset of the pages in a cache of size $N+1$: $\text{Cache}(N) \subseteq \text{Cache}(N+1)$.
- **`LRU` and `OPT`** satisfy the stack property → **immune** to Belady's anomaly.
- **`FIFO` and `RAND`** do **not** satisfy the stack property → **vulnerable** to Belady's anomaly.

### 13. What is Thrashing, and how do real OSes prevent/recover from it?
- **Thrashing:** Occurs when the combined **working sets** of active processes exceed physical RAM. Processes constantly evict each other's active pages, causing continuous page faults; the disk stays 100% busy while **CPU utilization collapses to near 0%**.
- **OS defenses:**
  - **Admission Control:** Temporarily suspend/swap out a subset of processes so the remaining processes' working sets fit in RAM.
  - **Page-Fault Frequency (PFF) / Working-Set control:** Track fault rate per process and adjust frame allocations dynamically.
  - **Linux OOM (Out-of-Memory) Killer:** When RAM + swap are exhausted, the kernel sacrifices (kills) a high-memory process so the rest of the system survives.

### 14. Does the OS wait until 0 physical frames are free before evicting pages?
- **NO!** Waiting until RAM is 100% full forces every page fault to block synchronously while evicting a page first.
- Real OSes run a background **Swap / Page Daemon** (e.g., `kswapd` on Linux) using two thresholds:
  - **Low Watermark (LW):** When free frames drop below `LW`, the daemon wakes up in the background.
  - **High Watermark (HW):** Daemon keeps evicting pages until free frames reach `HW`, then goes back to sleep.
- **Bonus benefit — Clustering/Grouping:** The daemon batches many dirty-page write-backs into a single **contiguous sequential disk write**, which is dramatically faster than random single-page writes!

### 15. Demand Paging vs. Prefetching & The 3 C's of Cache Misses
- **Demand Paging:** Load a page into RAM strictly when first faulted on (minimal wasted I/O, faster startup).
- **Prefetching / Prepaging:** When faulting on page $P$, proactively load $P+1$ (or more) during the same disk seek to exploit **spatial locality** (great for sequential scans/code).
- **3 C's of Misses:**
  1. **Compulsory (Cold-start):** First time a page is ever touched — unavoidable without prefetching.
  2. **Capacity:** Cache is smaller than the active working set.
  3. **Conflict:** Occurs in set-associative hardware caches when two addresses map to the same slot — **does NOT occur** in OS page replacement because RAM frames are **fully associative**!

### 16. Simulator Quirks vs. Real OS (Great "Catch the Trap" Points!)
- `paging-linear-translate.py` forbids `asize >= psize` and sizes $\ge 1\text{ GB}$ — in a real OS, `asize` is routinely **much larger** than physical RAM (thanks to demand paging & swap).
- `paging-policy.py`'s `CLOCK` does **not** use a deterministic circular hand — it samples pages **randomly** and uses a saturating integer counter up to `-b` (`clockbits`, default `2`), making high `-b` behave like a hybrid frequency+recency policy that can even beat `LRU` on 80-20 traces!
- `paging-policy.py` supports `MRU` (not `LFU`), even though `README.md` lists `LFU` in its help text!

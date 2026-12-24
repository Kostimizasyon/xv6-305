# Notes

## Running `threadtest` and `CPUS`

- `Makefile` defaults to `CPUS := 1`.
- On a single CPU (`CPUS=1`):
  - The unlocked run in `threadtest` (`run_test(0)`) relies on timer preemption to trigger lost updates on `counter++`.
  - Under contention, the ticket lock (`lock_acquire`) spins until the timer preempts the waiting thread and schedules the lock holder again.
- To test true concurrent execution across multiple cores, run:

  ```sh
  make qemu-nox CPUS=2
  ```

## Virtual Memory: Moving User Programs to Page 1 (`0x1000`)

- **Why leave page 0 empty?** To make the CPU's MMU automatically catch `NULL` pointer bugs in hardware at zero runtime cost (and zero physical RAM cost). Since `NULL` is address `0x0` (and `NULL->field` accesses `0x0 + offset` within `0x0000–0x0FFF`), leaving virtual page 0 unmapped turns silent memory reads/corruption into an immediate hardware page fault (trap 14, like Linux's `Segmentation fault`).
- User programs are moved from virtual page 0 (`0x0000`) to start at virtual page 1 (`0x1000`, i.e., `PGSIZE`):
  - Linked at `-Ttext 0x1000` in `Makefile` (leaving `initcode` at `-Ttext 0` because `userinit()` maps it at VA `0`).
  - Loaded starting at `sz = PGSIZE` in `exec()` so `allocuvm()` skips virtual page 0.
- Virtual page 0 (`0x0000–0x0FFF`) is **not** allocated to the kernel or the user — it is left **completely unmapped** (`PTE_P = 0`, no physical frame backing it).
  - The kernel remains mapped in high virtual memory (`KERNBASE = 0x80000000` and above).
  - Any user-mode dereference in `0x0000–0x0FFF` triggers a page fault (trap 14) and kills the process.
  - Any kernel-mode dereference in `0x0000–0x0FFF` triggers a kernel panic, which is why syscall pointer validation (`syscall.c`) must reject pointers in page 0.

## Final Review (Do Last)

- Go through all `// ?????` comments in `src/` to make sure everything is understood and clean up the placeholder comments before finishing:
  - `src/vm.c` (`uva2ka` — `// task 4 ?????`)
  - `src/ulib.c` (`thread_create` & `thread_join` — `// ??????`)

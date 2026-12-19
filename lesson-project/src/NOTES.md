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

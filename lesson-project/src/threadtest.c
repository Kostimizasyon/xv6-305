#include "types.h"
#include "stat.h"
#include "user.h"

#define NTHREADS 4
#define NITERS   100000

lock_t lk;
volatile int counter = 0;

void
worker(void *a, void *b)
{
  int use_lock = (int)a;
  int i;

  for (i = 0; i < NITERS; i++) {
    if (use_lock)
      lock_acquire(&lk);
    counter++;
    if (use_lock)
      lock_release(&lk);
  }
  exit();    // thread must exit, there is no real return address
}

int
run_test(int use_lock)
{
  int i, created = 0, ok = 1;

  counter = 0;
  for (i = 0; i < NTHREADS; i++) {
    if (thread_create(worker, (void *)use_lock, 0) < 0) {
      printf(1, "thread_create failed at thread %d\n", i);
      ok = 0;
      break;
    }
    created++;
  }
  for (i = 0; i < created; i++) {
    if (thread_join() < 0) {
      printf(1, "thread_join failed at thread %d\n", i);
      ok = 0;
    }
  }

  printf(1, "%s: counter = %d (expected %d)\n",
         use_lock ? "with lock   " : "without lock",
         counter, NTHREADS * NITERS);

  return ok && counter == NTHREADS * NITERS;
}

int
main(void)
{
  lock_init(&lk);

  run_test(0);                 // will usually be wrong (race condition)

  if (run_test(1))             // must be exactly 400000 (NTHREADS * NITERS)
    printf(1, "PASS\n");
  else
    printf(1, "FAIL\n");

  exit();
}

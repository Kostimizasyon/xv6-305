// Task 4: Virtual Memory - User-space test program
//
// Tests run step by step:
//   [1] Null deref         - child reads *0; expects trap 14 (err 4) and child killed.
//   [2] Null syscall ptr   - write(1, 0, 4); expects -1 without kernel panic.
//   [3] Bad protect args   - unaligned addr, len <= 0, addr 0, OOB; expects -1.
//   [4] mprotect + fork    - read succeeds, forked child write traps (err 7),
//                            munprotect restores write access.

#include "types.h"
#include "stat.h"
#include "user.h"
#include "mmu.h"

static void
test_null_deref(void)
{
  printf(1, "[1] Testing null pointer dereference...\n");
  int pid = fork();
  if(pid == 0){
    volatile int *p = (int*)0;
    int val = *p; // Should trap (trap 14) and kill child
    printf(1, "FAIL: read *0 = %d without trapping!\n", val);
    exit();
  }
  wait();
  printf(1, "    (parent survived; child should have been killed by trap 14)\n");
}

static void
test_null_syscall(void)
{
  printf(1, "[2] Testing null pointer passed to syscall...\n");
  int r = write(1, (void*)0, 4);
  if(r == -1)
    printf(1, "PASS: write(1, 0, 4) returned -1\n");
  else
    printf(1, "FAIL: write(1, 0, 4) returned %d\n", r);
}

static void
test_mprotect_errors(char *page)
{
  printf(1, "[3] Testing mprotect/munprotect error cases...\n");
  int ok = 1;

  if(mprotect(page + 1, 1) != -1) { printf(1, "FAIL: unaligned addr\n"); ok = 0; }
  if(mprotect(page, 0) != -1)     { printf(1, "FAIL: len == 0\n"); ok = 0; }
  if(mprotect(page, -1) != -1)    { printf(1, "FAIL: len < 0\n"); ok = 0; }
  if(mprotect((void*)0, 1) != -1) { printf(1, "FAIL: addr == 0\n"); ok = 0; }
  if(mprotect(page, 99999) != -1) { printf(1, "FAIL: len out of bounds\n"); ok = 0; }
  if(munprotect(page + 4, 1) != -1){ printf(1, "FAIL: munprotect unaligned\n"); ok = 0; }

  if(ok)
    printf(1, "PASS: all invalid calls returned -1\n");
}

static void
test_mprotect_and_fork(char *page)
{
  printf(1, "[4] Testing mprotect read/write, fork inheritance, and munprotect...\n");
  *page = 42;

  if(mprotect(page, 1) != 0){
    printf(1, "FAIL: mprotect failed\n");
    return;
  }

  // Reading should still succeed.
  if(*page != 42){
    printf(1, "FAIL: read after mprotect got %d\n", *page);
    return;
  }
  printf(1, "PASS: read after mprotect succeeded (*page == %d)\n", *page);

  // Child inherits read-only protection across fork().
  int pid = fork();
  if(pid == 0){
    *page = 99; // Should trap (trap 14) and kill child
    printf(1, "FAIL: child wrote to inherited mprotected page!\n");
    exit();
  }
  wait();
  printf(1, "    (child write on inherited mprotect page should have trapped)\n");

  // Unprotect and verify write now succeeds.
  if(munprotect(page, 1) != 0){
    printf(1, "FAIL: munprotect failed\n");
    return;
  }
  *page = 77;
  if(*page == 77)
    printf(1, "PASS: write after munprotect succeeded (*page == %d)\n", *page);
  else
    printf(1, "FAIL: write after munprotect did not stick\n");
}

int
main(void)
{
  // Allocate a guaranteed page-aligned page via sbrk.
  char *cur = sbrk(0);
  uint rem = (uint)cur % PGSIZE;
  if(rem != 0)
    sbrk(PGSIZE - rem);
  char *page = sbrk(PGSIZE);

  test_null_deref();
  test_null_syscall();
  test_mprotect_errors(page);
  test_mprotect_and_fork(page);

  printf(1, "vm_test complete.\n");
  exit();
}

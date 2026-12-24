#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "pstat.h"

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  exit();
  return 0;  // not reached
}

int
sys_wait(void)
{
  return wait();
}

int
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

int
sys_getpid(void)
{
  return myproc()->pid;
}

int
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// task 2
int
sys_settickets(void) 
{
  int number;

  // fetch the first arg in the syscall
  if (argint(0, &number) < 0 || number < 1) {
    return -1;
  }
  // get the active process
  struct proc *curproc = myproc();
  // set the ticket count
  curproc->tickets = number;
  return 0;
}

int 
sys_getpinfo(void) 
{
  struct pstat* ps;
  int n;

  // get the adress of ptr
  if ( argptr(0, (char**)&ps, sizeof(*ps)) < 0 ) {
    return -1;
  }

  // modify the ps with the proctable
  return getpinfo(ps);
}

// task 3

int
sys_clone(void)
{
  char *fcn, *stack;
  int arg1, arg2;

  // take args
  if(argptr(0, &fcn, sizeof(void*)) < 0)
    return -1;
  // once again taking argint as we cannot know the type, and cannot 
  // know size
  if(argint(1, &arg1) < 0)
    return -1;
  if(argint(2, &arg2) < 0)
    return -1;
  if(argptr(3, &stack, PGSIZE) < 0)
    return -1;

  return clone((void(*)(void*, void*))fcn, (void*)arg1, (void*)arg2, (void*)stack);
}

int
sys_join(void)
{
  char *stack;

  if(argptr(0, &stack, sizeof(void*)) < 0)
    return -1;

  return join((void**)stack);
}

// task 4

int
sys_mprotect(void)
{
  int addr, len;

  if(argint(0, &addr) < 0 || argint(1, &len) < 0)
    return -1;

  return mprotect(( void* ) addr, len);
  
}
int
sys_munprotect(void)
{

  int addr, len;

  if(argint(0, &addr) < 0 || argint(1, &len) < 0)
    return -1;

  return munprotect(( void* ) addr, len);
}

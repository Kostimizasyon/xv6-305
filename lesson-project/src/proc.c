#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "x86.h"
#include "proc.h"
#include "spinlock.h"
#include "pstat.h"

static unsigned long rand_state = 1;

// task 2
// no clue how it works ngl

uint
rand() {
  rand_state = rand_state * 1664525 + 1013904223;
  
  return (uint)( rand_state >> 8 );
}

struct {
  struct spinlock lock;
  struct proc proc[NPROC];
} ptable;

static struct proc *initproc;
static struct pstat pstat;

int nextpid = 1;
extern void forkret(void);
extern void trapret(void);

static void wakeup1(void *chan);

void
pinit(void)
{
  initlock(&ptable.lock, "ptable");
}

// Must be called with interrupts disabled
int
cpuid() {
  return mycpu()-cpus;
}

// Must be called with interrupts disabled to avoid the caller being
// rescheduled between reading lapicid and running through the loop.
struct cpu*
mycpu(void)
{
  int apicid, i;
  
  if(readeflags()&FL_IF)
    panic("mycpu called with interrupts enabled\n");
  
  apicid = lapicid();
  // APIC IDs are not guaranteed to be contiguous. Maybe we should have
  // a reverse map, or reserve a register to store &cpus[i].
  for (i = 0; i < ncpu; ++i) {
    if (cpus[i].apicid == apicid)
      return &cpus[i];
  }
  panic("unknown apicid\n");
}

// Disable interrupts so that we are not rescheduled
// while reading proc from the cpu structure
struct proc*
myproc(void) {
  struct cpu *c;
  struct proc *p;
  pushcli();
  c = mycpu();
  p = c->proc;
  popcli();
  return p;
}

//PAGEBREAK: 32
// Look in the process table for an UNUSED proc.
// If found, change state to EMBRYO and initialize
// state required to run in the kernel.
// Otherwise return 0.
static struct proc*
allocproc(void)
{
  struct proc *p;
  char *sp;

  acquire(&ptable.lock);

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++)
    if(p->state == UNUSED)
      goto found;

  release(&ptable.lock);
  return 0;

found:
  p->state = EMBRYO;
  p->pid = nextpid++;

  // task 2
  p->tickets = 1;
  p->ticks = 0;

  release(&ptable.lock);

  // Allocate kernel stack.
  if((p->kstack = kalloc()) == 0){
    p->state = UNUSED;
    return 0;
  }
  sp = p->kstack + KSTACKSIZE;

  // Leave room for trap frame.
  sp -= sizeof *p->tf;
  p->tf = (struct trapframe*)sp;

  // Set up new context to start executing at forkret,
  // which returns to trapret.
  sp -= 4;
  *(uint*)sp = (uint)trapret;

  sp -= sizeof *p->context;
  p->context = (struct context*)sp;
  memset(p->context, 0, sizeof *p->context);
  p->context->eip = (uint)forkret;

  return p;
}

//PAGEBREAK: 32
// Set up first user process.
void
userinit(void)
{
  struct proc *p;
  extern char _binary_initcode_start[], _binary_initcode_size[];

  p = allocproc();
  
  initproc = p;
  if((p->pgdir = setupkvm()) == 0)
    panic("userinit: out of memory?");
  inituvm(p->pgdir, _binary_initcode_start, (int)_binary_initcode_size);
  p->sz = PGSIZE;
  memset(p->tf, 0, sizeof(*p->tf));
  p->tf->cs = (SEG_UCODE << 3) | DPL_USER;
  p->tf->ds = (SEG_UDATA << 3) | DPL_USER;
  p->tf->es = p->tf->ds;
  p->tf->ss = p->tf->ds;
  p->tf->eflags = FL_IF;
  p->tf->esp = PGSIZE;
  p->tf->eip = 0;  // beginning of initcode.S

  safestrcpy(p->name, "initcode", sizeof(p->name));
  p->cwd = namei("/");

  // this assignment to p->state lets other cores
  // run this process. the acquire forces the above
  // writes to be visible, and the lock is also needed
  // because the assignment might not be atomic.
  acquire(&ptable.lock);

  p->state = RUNNABLE;

  release(&ptable.lock);
}

// Grow current process's memory by n bytes.
// Return 0 on success, -1 on failure.
int
growproc(int n)
{
  uint sz;
  struct proc *curproc = myproc();

  sz = curproc->sz;
  if(n > 0){
    if((sz = allocuvm(curproc->pgdir, sz, sz + n)) == 0)
      return -1;
  } else if(n < 0){
    if((sz = deallocuvm(curproc->pgdir, sz, sz + n)) == 0)
      return -1;
  }
  curproc->sz = sz;
  switchuvm(curproc);
  return 0;
}

// Create a new process copying p as the parent.
// Sets up stack to return as if from system call.
// Caller must set state of returned proc to RUNNABLE.
int
fork(void)
{
  int i, pid;
  struct proc *np;
  struct proc *curproc = myproc();

  // Allocate process.
  if((np = allocproc()) == 0){
    return -1;
  }

  // Copy process state from proc.
  if((np->pgdir = copyuvm(curproc->pgdir, curproc->sz)) == 0){
    kfree(np->kstack);
    np->kstack = 0;
    np->state = UNUSED;
    return -1;
  }
  np->sz = curproc->sz;
  np->parent = curproc;

  // task 2
  np->tickets = curproc->tickets;

  *np->tf = *curproc->tf;

  // Clear %eax so that fork returns 0 in the child.
  np->tf->eax = 0;

  for(i = 0; i < NOFILE; i++)
    if(curproc->ofile[i])
      np->ofile[i] = filedup(curproc->ofile[i]);
  np->cwd = idup(curproc->cwd);

  safestrcpy(np->name, curproc->name, sizeof(curproc->name));

  pid = np->pid;

  acquire(&ptable.lock);

  np->state = RUNNABLE;

  release(&ptable.lock);

  return pid;
}

// Exit the current process.  Does not return.
// An exited process remains in the zombie state
// until its parent calls wait() to find out it exited.
void
exit(void)
{
  struct proc *curproc = myproc();
  struct proc *p;
  int fd;

  if(curproc == initproc)
    panic("init exiting");

  // Close all open files.
  for(fd = 0; fd < NOFILE; fd++){
    if(curproc->ofile[fd]){
      fileclose(curproc->ofile[fd]);
      curproc->ofile[fd] = 0;
    }
  }

  begin_op();
  iput(curproc->cwd);
  end_op();
  curproc->cwd = 0;

  acquire(&ptable.lock);

  // Parent might be sleeping in wait().
  wakeup1(curproc->parent);

  // Pass abandoned children to init.
  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    if(p->parent == curproc){
      p->parent = initproc;
      if(p->state == ZOMBIE)
        wakeup1(initproc);
    }
  }

  // Jump into the scheduler, never to return.
  curproc->state = ZOMBIE;
  sched();
  panic("zombie exit");
}

// Wait for a child process to exit and return its pid.
// Return -1 if this process has no children.
int
wait(void)
{
  struct proc *p, *q;
  int havekids, pid, shared;
  struct proc *curproc = myproc();
  
  acquire(&ptable.lock);
  for(;;){
    // Scan through table looking for exited children.
    havekids = 0;
    for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
      // task 3
      // we add checking if the new proc is a curproc
      if(p->parent != curproc || p->pgdir == curproc->pgdir)
        continue;
      havekids = 1;
      if(p->state == ZOMBIE){
        // Found one.
        pid = p->pid;
        kfree(p->kstack);
        p->kstack = 0;

        // Free address space only if no other process/thread still references it.
        shared = 0;
        for(q = ptable.proc; q < &ptable.proc[NPROC]; q++){
          if(q != p && q->state != UNUSED && q->pgdir == p->pgdir){
            shared = 1;
            break;
          }
        }

        if (!shared)
          freevm(p->pgdir);

        p->pgdir = 0;
        p->sz = 0;
        p->ustack = 0;
        p->pid = 0;
        p->parent = 0;
        p->name[0] = 0;
        p->killed = 0;
        p->state = UNUSED;
        release(&ptable.lock);
        return pid;
      }
    }

    // No point waiting if we don't have any children.
    if(!havekids || curproc->killed){
      release(&ptable.lock);
      return -1;
    }

    // Wait for children to exit.  (See wakeup1 call in proc_exit.)
    sleep(curproc, &ptable.lock);  //DOC: wait-sleep
  }
}

//PAGEBREAK: 42
// Per-CPU process scheduler.
// Each CPU calls scheduler() after setting itself up.
// Scheduler never returns.  It loops, doing:
//  - choose a process to run
//  - swtch to start running that process
//  - eventually that process transfers control
//      via swtch back to the scheduler.
void
scheduler(void)
{
  struct proc *p = 0;
  struct cpu *c = mycpu();

  // task 2
  struct proc *winner = 0;
  uint total_tickets;
  uint rand_num;
  uint selected_interval;
  int i;

  c->proc = 0;

  for(;;){

    total_tickets = 0;

    // Enable interrupts on this processor.
    sti();

    // Loop over process table looking for process to run.
    acquire(&ptable.lock);

    for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
      if(p->state != RUNNABLE)
        continue;
      total_tickets += p->tickets;
    }

    // if no process exists just try again
    if (total_tickets < 1) {
       release(&ptable.lock);
       continue;
    }

    // match interval to process that needs to run, continue till no process remains

      #ifdef RIGGED

      selected_interval = FIXED_TICKET;
      
      #else

      // get a rand num
      rand_num = rand();

      // get the interval of the winner
      selected_interval = rand_num % total_tickets;

      #endif

      // as memory is a larger concern than runtime i will do this instead of 
      // one less for loop with an array holding info
      uint curr = 0;
      i = -1;

      for(p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
        // get index of the winner
        i++;

        if(p->state != RUNNABLE) {
          // dont count tickets for non runnable processes
          continue;
        }

        curr += p->tickets;
        if (curr > selected_interval) {
          winner = p;
          winner->ticks++;

          #ifdef RIGGED

          // redistribute the tickets and punish the winning process
          if (winner->ticks >= TICK_LIMIT) {
            // never drop below 1 ticket
            int removed = PUNISHMENT;
            if (winner->tickets - removed < 1)
              removed = winner->tickets - 1;

            winner->tickets -= removed;

            // give the removed tickets to other runnable processes, 1 each
            struct proc *q;
            for (q = ptable.proc; q < &ptable.proc[NPROC] && removed > 0; q++) {
              if (q->state != RUNNABLE || q == winner)
                continue;
              q->tickets += 1;
              removed--;
            }
          }

          #endif

          break;
        }       

    }

      pstat.inuse[i] = 1;
      pstat.tickets[i] = winner->tickets;
      pstat.pid[i] = winner->pid;
      pstat.ticks[i] = winner->ticks;

      // Switch to winner
      c->proc = winner;

      switchuvm(winner);

      winner->state = RUNNING;

      swtch(&(c->scheduler), winner->context);

      switchkvm();

      // reset the proc
      c->proc = 0;

      release(&ptable.lock);

    // og

    // for(;;){
    //   // Enable interrupts on this processor.
    //   sti();
    //
    //   // Loop over process table looking for process to run.
    //   acquire(&ptable.lock);
    //   for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    //     if(p->state != RUNNABLE)
    //       continue;
    //
    //     // Switch to chosen process.  It is the process's job
    //     // to release ptable.lock and then reacquire it
    //     // before jumping back to us.
    //     c->proc = p;
    //     switchuvm(p);
    //     p->state = RUNNING;
    //
    //     swtch(&(c->scheduler), p->context);
    //     switchkvm();
    //
    //     // Process is done running for now.
    //     // It should have changed its p->state before coming back.
    //     c->proc = 0;
    //   }
    //   release(&ptable.lock);
    //
    // }
  }
}

// Enter scheduler.  Must hold only ptable.lock
// and have changed proc->state. Saves and restores
// intena because intena is a property of this
// kernel thread, not this CPU. It should
// be proc->intena and proc->ncli, but that would
// break in the few places where a lock is held but
// there's no process.
void
sched(void)
{
  int intena;
  struct proc *p = myproc();

  if(!holding(&ptable.lock))
    panic("sched ptable.lock");
  if(mycpu()->ncli != 1)
    panic("sched locks");
  if(p->state == RUNNING)
    panic("sched running");
  if(readeflags()&FL_IF)
    panic("sched interruptible");
  intena = mycpu()->intena;
  swtch(&p->context, mycpu()->scheduler);
  mycpu()->intena = intena;
}

// Give up the CPU for one scheduling round.
void
yield(void)
{
  acquire(&ptable.lock);  //DOC: yieldlock
  myproc()->state = RUNNABLE;
  sched();
  release(&ptable.lock);
}

// A fork child's very first scheduling by scheduler()
// will swtch here.  "Return" to user space.
void
forkret(void)
{
  static int first = 1;
  // Still holding ptable.lock from scheduler.
  release(&ptable.lock);

  if (first) {
    // Some initialization functions must be run in the context
    // of a regular process (e.g., they call sleep), and thus cannot
    // be run from main().
    first = 0;
    iinit(ROOTDEV);
    initlog(ROOTDEV);
  }

  // Return to "caller", actually trapret (see allocproc).
}

// Atomically release lock and sleep on chan.
// Reacquires lock when awakened.
void
sleep(void *chan, struct spinlock *lk)
{
  struct proc *p = myproc();
  
  if(p == 0)
    panic("sleep");

  if(lk == 0)
    panic("sleep without lk");

  // Must acquire ptable.lock in order to
  // change p->state and then call sched.
  // Once we hold ptable.lock, we can be
  // guaranteed that we won't miss any wakeup
  // (wakeup runs with ptable.lock locked),
  // so it's okay to release lk.
  if(lk != &ptable.lock){  //DOC: sleeplock0
    acquire(&ptable.lock);  //DOC: sleeplock1
    release(lk);
  }
  // Go to sleep.
  p->chan = chan;
  p->state = SLEEPING;

  sched();

  // Tidy up.
  p->chan = 0;

  // Reacquire original lock.
  if(lk != &ptable.lock){  //DOC: sleeplock2
    release(&ptable.lock);
    acquire(lk);
  }
}

//PAGEBREAK!
// Wake up all processes sleeping on chan.
// The ptable lock must be held.
static void
wakeup1(void *chan)
{
  struct proc *p;

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++)
    if(p->state == SLEEPING && p->chan == chan)
      p->state = RUNNABLE;
}

// Wake up all processes sleeping on chan.
void
wakeup(void *chan)
{
  acquire(&ptable.lock);
  wakeup1(chan);
  release(&ptable.lock);
}

// Kill the process with the given pid.
// Process won't exit until it returns
// to user space (see trap in trap.c).
int
kill(int pid)
{
  struct proc *p;

  acquire(&ptable.lock);
  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    if(p->pid == pid){
      p->killed = 1;
      // Wake process from sleep if necessary.
      if(p->state == SLEEPING)
        p->state = RUNNABLE;
      release(&ptable.lock);
      return 0;
    }
  }
  release(&ptable.lock);
  return -1;
}

//PAGEBREAK: 36
// Print a process listing to console.  For debugging.
// Runs when user types ^P on console.
// No lock to avoid wedging a stuck machine further.
void
procdump(void)
{
  static char *states[] = {
  [UNUSED]    "unused",
  [EMBRYO]    "embryo",
  [SLEEPING]  "sleep ",
  [RUNNABLE]  "runble",
  [RUNNING]   "run   ",
  [ZOMBIE]    "zombie"
  };
  int i;
  struct proc *p;
  char *state;
  uint pc[10];

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    if(p->state == UNUSED)
      continue;
    if(p->state >= 0 && p->state < NELEM(states) && states[p->state])
      state = states[p->state];
    else
      state = "???";
    cprintf("%d %s %s", p->pid, state, p->name);
    if(p->state == SLEEPING){
      getcallerpcs((uint*)p->context->ebp+2, pc);
      for(i=0; i<10 && pc[i] != 0; i++)
        cprintf(" %p", pc[i]);
    }
    cprintf("\n");
  }
}

// task 2
int
getpinfo(struct pstat *ps)
{
  // nullcheck
  if(ps == 0)
    return -1;

  struct proc *p;
  int i = 0;

  // lock the table so we dont trigger a race / corrupt data
  acquire(&ptable.lock);

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++, i++){
    if(p->state != UNUSED){
      ps->inuse[i] = 1;
      ps->pid[i] = p->pid;
      ps->tickets[i] = p->tickets;
      ps->ticks[i] = p->ticks;
    }
    else {
      ps->inuse[i] = 0;
      ps->pid[i] = 0;
      ps->tickets[i] = 0;
      ps->ticks[i] = 0;
    }
  }

  release(&ptable.lock);
  return 0;
}

// task 3

// we need to create the new process, copy over necesary
// data from the cur proc, give it its own stack, will call exit
// after passed func is done

int 
clone(void (*func)(void*, void* ), void* arg1, void* arg2, void* stack) 
{
  int i, pid;
  struct proc *np;

  struct proc *parent = myproc();

  // validate the stack
  if(stack == 0 || ((uint)stack % PGSIZE) != 0)
    return -1;

  // since the processes memory lives inside of the parent, it shouldnt overflow the parent
  if((uint)stack >= parent->sz || (uint)stack + PGSIZE > parent->sz)
    return -1;

  // Allocate process.
  if((np = allocproc()) == 0)
    return -1;

  // copy over data from parent
  np->sz = parent->sz;
  np->parent = parent;

  // parent and child share same memory space
  np->pgdir = parent->pgdir;

  // new field
  np->ustack = stack;

  // copy over trapframe
  *np->tf = *parent->tf;

  // clear eax so the child sees 0 if inspected
  np->tf->eax = 0;

  // execute the given func in userland (cdecl)
  uint ustack[3];
  uint sp = (uint)stack  + PGSIZE;

  // stack grows downward
  ustack[0] = 0xffffffff;
  ustack[1] = (uint) arg1;
  ustack[2] = (uint) arg2;

  // go back so the sp points to the correct part of the stack to write
  sp -= sizeof(ustack);

  // write the 12 bites into the processes stack
  if(copyout(np->pgdir, sp, ustack, sizeof(ustack)) < 0){
    kfree(np->kstack);
    np->kstack = 0;
    acquire(&ptable.lock);
    // freeuvm
    np->pgdir = 0;
    np->sz = 0;
    np->parent = 0;
    np->ustack = 0;
    np->pid = 0;
    np->state = UNUSED;
    release(&ptable.lock);
    return -1;
  }

  // set the sp
  np->tf->esp = sp;

  // set pc to the new func so it immediatly gets ran
  np->tf->eip = (uint)func;

  // Copy open file descriptors, cwd, and name as in fork().
  for(i = 0; i < NOFILE; i++)
    if(parent->ofile[i])
      np->ofile[i] = filedup(parent->ofile[i]);
  np->cwd = idup(parent->cwd);
  safestrcpy(np->name, parent->name, sizeof(parent->name));

  pid = np->pid;

  acquire(&ptable.lock);
  np->state=RUNNABLE;
  release(&ptable.lock);

  return pid;
}

// Wait for a child thread sharing the caller's address space to exit.
// Copies the thread's user stack address into *stack and returns its PID, or -1 if none.
int
join(void **stack)
{
  struct proc *p;
  int havekids, pid;
  struct proc *curproc = myproc();

  if(stack == 0)
    return -1;

  acquire(&ptable.lock);
  for(;;){
    havekids = 0;
    for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
      // we added the or to check for child processes
      if(p->parent != curproc || p->pgdir != curproc->pgdir)
        continue;
      // found a child
      havekids = 1;
      // if zombie kill it
      if(p->state == ZOMBIE){
        pid = p->pid;
        *stack = p->ustack;
        kfree(p->kstack);
        p->kstack = 0;
        p->pgdir = 0;  
        p->sz = 0;
        p->ustack = 0;
        p->pid = 0;
        p->parent = 0;
        p->name[0] = 0;
        p->killed = 0;
        p->state = UNUSED;
        release(&ptable.lock);
        return pid;
      }
    }

    if(!havekids || curproc->killed){
      release(&ptable.lock);
      return -1;
    }

    sleep(curproc, &ptable.lock);
  }
}

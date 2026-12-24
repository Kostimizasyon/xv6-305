#include "types.h"
#include "stat.h"
#include "fcntl.h"
#include "user.h"
#include "x86.h"

// task 3
#include "mmu.h"

char*
strcpy(char *s, const char *t)
{
  char *os;

  os = s;
  while((*s++ = *t++) != 0)
    ;
  return os;
}

int
strcmp(const char *p, const char *q)
{
  while(*p && *p == *q)
    p++, q++;
  return (uchar)*p - (uchar)*q;
}

uint
strlen(const char *s)
{
  int n;

  for(n = 0; s[n]; n++)
    ;
  return n;
}

void*
memset(void *dst, int c, uint n)
{
  stosb(dst, c, n);
  return dst;
}

char*
strchr(const char *s, char c)
{
  for(; *s; s++)
    if(*s == c)
      return (char*)s;
  return 0;
}

char*
gets(char *buf, int max)
{
  int i, cc;
  char c;

  for(i=0; i+1 < max; ){
    cc = read(0, &c, 1);
    if(cc < 1)
      break;
    buf[i++] = c;
    if(c == '\n' || c == '\r')
      break;
  }
  buf[i] = '\0';
  return buf;
}

int
stat(const char *n, struct stat *st)
{
  int fd;
  int r;

  fd = open(n, O_RDONLY);
  if(fd < 0)
    return -1;
  r = fstat(fd, st);
  close(fd);
  return r;
}

int
atoi(const char *s)
{
  int n;

  n = 0;
  while('0' <= *s && *s <= '9')
    n = n*10 + *s++ - '0';
  return n;
}

void*
memmove(void *vdst, const void *vsrc, int n)
{
  char *dst;
  const char *src;

  dst = vdst;
  src = vsrc;
  while(n-- > 0)
    *dst++ = *src++;
  return vdst;
}

// task 3

// LOCK 

// Atomic fetch-and-add using x86 lock; xaddl.
// Atomically adds `value` to *addr and returns the old value of *addr.
static inline uint
atomic_add(volatile uint *addr, uint value)
{
  asm volatile("lock; xaddl %0, %1"
               : "+r" (value), "+m" (*addr)
               :
               : "memory", "cc");
  return value;
}

// default init the lock
void 
lock_init(lock_t* lock) {
  lock->ticket = 0;
  lock->turn = 0;
}

// try to get lock, wait till we get it
void 
lock_acquire(lock_t* lock) {

  volatile uint myturn = atomic_add(&lock->ticket, 1);

  // wait for our turn
  while (lock->turn != myturn); 

  __sync_synchronize();
}

// release lock
void 
lock_release(lock_t* lock) {
  __sync_synchronize();
  atomic_add(&lock->turn, 1);
}

// THREAD

// Allocate a page-aligned 1-page user stack via malloc() and start a thread via clone().
// Stores the original malloc() pointer just below the aligned stack so thread_join()
// can safely pass the exact original pointer to free().
int
thread_create(void (*start_routine)(void *, void *), void *arg1, void *arg2)
{
  // clone requires page aligned memory, we get twice that cuz malloc could
  // give fragmented memory etc
  void *raw = malloc(2 * PGSIZE);
  if(raw == 0)
    return -1;

  // move addr down 4 from the stack
  uint addr = (uint)raw + sizeof(void*);
  // round and set the stack in to the next page boundary
  void *stack = (void*)((addr + PGSIZE - 1) & ~(PGSIZE - 1));
  // write raw into 4 bits before the stack
  ((void**)stack)[-1] = raw;

  int pid = clone(start_routine, arg1, arg2, stack);

  if(pid < 0){
    free(raw);
    return -1;
  }
  return pid;
}

// Wait for a child thread to exit, free its malloc()'d stack buffer, and return its PID.
int 
thread_join(void)
{
  void* stack;

  // join the latest threads.
  int pid = join(&stack);

  // if error in join return error
  if(pid < 0)
    return -1;

  // get the memory of the child
  void *raw = ((void**) stack)[-1];

  // free the allocated memory
  free(raw);
  return pid;
}

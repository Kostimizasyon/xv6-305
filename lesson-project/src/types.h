typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;
typedef uint pde_t;

// task 3
typedef struct {
	volatile uint ticket;
	volatile uint turn;
} lock_t;

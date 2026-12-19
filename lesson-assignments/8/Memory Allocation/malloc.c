#include <stdio.h>
#include <stdlib.h>

int 
main() {

	volatile int* data = malloc(100 * sizeof(int));

	// acess to legal memory
	data[99] = 0;

	printf("Hello\n");

	// acess to illegal memory?
	data[100] = 0;

	printf("Hello\n");

	return 0;
}

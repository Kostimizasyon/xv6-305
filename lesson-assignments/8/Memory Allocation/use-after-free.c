#include <stdlib.h>
#include <stdio.h>

int 
main() {

	int* use = malloc(10 * sizeof(int));

	free(use);

	// use after free
	printf("%d\n", *use);

}

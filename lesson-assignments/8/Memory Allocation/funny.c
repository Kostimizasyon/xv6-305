#include <stdlib.h>

int
main() {

	int* arr = malloc(100 * sizeof(int));

	free(arr + 60);
}

# 1

Seg fault, trying to acess a uninitilized memory

# 2

what is gdb explain @agy

# 3

Invalid read

# 4

Nothing will happen with regular gcc and gdb as we dont crash the
program will free on return.

Valgrind will find the issue

# 5

Undefined behavior to write into memory we dont own but no crash

# 6

Acessing freed memory, anything can happen undefined behavior #valgrind

# 7

Compiler catches this issue

# 8

I dont even gotta code, keeping on reallocing will be quite
inneficient thats why stuff like vector in CPP alloc predetermined
amounts of bytes (usually powers of 4)

# 9

Man gdb
Man valgrind


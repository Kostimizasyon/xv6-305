# file-implementation (`vsfs.py`)

1) Run with different random seeds (`17`, `18`, `19`, `20`) and figure out which operation took place between each state change (use `-c` to check):
```sh
python vsfs.py -s 17
python vsfs.py -s 18
python vsfs.py -s 19
python vsfs.py -s 20
```

Seed 18 only:

mkdir
create
mkdir
write
create
create
close 
write
close
close

-> add to cheatsheet that close DOESNT remove the file unlink does.


2) Run with `-r` (reverse mode) on seeds `21`, `22`, `23`, `24` and guess the state changes. What can you conclude about how inodes and data blocks are allocated?
```sh
python vsfs.py -s 21 -r
python vsfs.py -s 22 -r
python vsfs.py -s 23 -r
python vsfs.py -s 24 -r
```

Seed 23 only:

+ d : a 1 r 2 
+ f : a -1 r 1
- f : a -1 r 1
+ f : a -1 r 1
+ f : a -1 r 1
r + 1 to 2 back
r - 1 to 3 back
r + 1 to 4 back
a = 2 to 5 back
+ f : a -1 r 1

3) Reduce data blocks (`-d`) to a very low number (e.g., `2`) and run for ~100 requests. What types of files end up in the file system? What types of operations fail?
```sh
python vsfs.py -d 2 -n 100 -c -p
python vsfs.py -d 3 -n 100 -c -p
```

We run out of data blocks.

4) Reduce inodes (`-i`) to a very low number. What types of operations succeed? Which usually fail? What is the final state likely to be?
```sh
python vsfs.py -i 2 -n 100 -c -p
python vsfs.py -i 3 -n 100 -c -p
```

We can do writes unlinks links but not many creat or mkdirs


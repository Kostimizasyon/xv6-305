# vm-beyondphys-policy

1) Compute whether each access is a hit or miss for `FIFO`, `LRU`, and `OPT`:
```sh
python paging-policy.py -s 0 -n 10 -p FIFO
python paging-policy.py -s 0 -n 10 -p LRU
python paging-policy.py -s 0 -n 10 -p OPT

python paging-policy.py -s 1 -n 10 -p FIFO
python paging-policy.py -s 1 -n 10 -p LRU
python paging-policy.py -s 1 -n 10 -p OPT

python paging-policy.py -s 2 -n 10 -p FIFO
python paging-policy.py -s 2 -n 10 -p LRU
python paging-policy.py -s 2 -n 10 -p OPT
```

LRU moves the hits to the most right. Normal fifo otherwise.

OPT is straight up cheating

MRU hits go to most right, but always replace the newest addition.

RAND just pick a random one and pop it.

CLOCK 

2) For `-C 5`, generate worst-case streams for `FIFO`, `LRU`, and `MRU`. How much bigger of a cache is needed to improve performance dramatically and approach `OPT`?
```sh
python paging-policy.py -C 5 -p FIFO -a 0,1,2,3,4,5,0,1,2,3,4,5 -c
python paging-policy.py -C 5 -p LRU -a 0,1,2,3,4,5,0,1,2,3,4,5 -c
python paging-policy.py -C 5 -p MRU -a 0,1,2,3,4,5,4,5,4,5,4,5 -c
```

- **FIFO (`-C 5`):** `0,1,2,3,4,5,0,1,2,3,4,5` (loop of `cache size + 1` = 6 pages → 0% hits).
- **LRU (`-C 5`):** `0,1,2,3,4,5,0,1,2,3,4,5` (same 6-page loop; no hits so it behaves like FIFO → 0% hits).
- **MRU (`-C 5`):** `0,1,2,3,4,5,4,5,4,5,4,5` (fills `[0,1,2,3,4]`, then `5` evicts `4` and `4` evicts `5` forever → 0% hits).
- **Bigger cache needed:** Just **+1 page (`-C 6`)** — all 6 unique pages fit in cache, so after 6 cold misses everything hits and matches `OPT`.


3) Generate a random trace (Python/Perl). How would you expect the different policies to perform on it?
```sh
python paging-policy.py -f rand.txt -p <FIFO|LRU|RAND|CLOCK|OPT> -C <size> -c -N
```

OPT will always be the best.

OPT >

???

4) Generate a trace with locality. How does `LRU` perform? How much better than `RAND`? How does `CLOCK` do with different `-b`?
```sh
python paging-policy.py -f loc.txt -p <LRU|RAND|CLOCK|OPT> -b <bits> -C <size> -c -N
```

???


5) Run `valgrind` on a real app (`ls`), mask/shift addresses into VPNs, find how big of a cache is needed, and plot the working-set curve.
```sh
valgrind --tool=lackey --trace-mem=yes ls
python paging-policy.py -f ls_vpns.txt -p LRU -C <size> -c -N
```

???

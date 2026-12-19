Note: Run all commands from lesson-assignments/8/vm-mechanism/.
      Run without -c first to compute translations by hand, then add -c to verify.

================================================================================
HOW BASE-AND-BOUNDS WORKS (relocation.py)
================================================================================

The hardware uses two registers to isolate and relocate a process in RAM:

  - base  : Starting physical address where the process's VA 0 is placed.
            Shifts every valid address: PA = base + VA.
            Does NOT affect bounds checking.

  - limit : Size of the valid virtual address region (0 .. limit - 1).
            Any VA >= limit triggers a SEGMENTATION VIOLATION.

  - asize : Total virtual address space size (default 1k = 1024).
            Generated VAs are in [0, asize - 1].

  - psize : Total physical memory size (default 16k = 16384).
            The process must fit in RAM: base + limit <= psize.

Defaults: asize = 1k (1024), psize = 16k (16384), num = 5, single upward growth.

================================================================================
FLAGS REFERENCE (relocation.py)
================================================================================

  Flag  Long Flag      Default  What It Does
  ----  -------------  -------  ------------------------------------------------
  -s    --seed         0        Random seed for base, limit, and VAs
  -a    --asize        1k       Virtual address space size (supports k, m, g)
  -p    --physmem      16k      Physical memory size (k, m, g; must be > asize)
  -n    --addresses    5        Number of random virtual addresses to generate
  -b    --b            -1       Base register value (-1 = random)
  -l    --l            -1       Limit / bounds register value (-1 = random)
  -c    --compute      False    Compute and print PAs / segmentation violations

================================================================================

1)
```sh
python3 relocation.py -s 1 -c
python3 relocation.py -s 2 -c
python3 relocation.py -s 3 -c
```

2)
```sh
python3 relocation.py -s 0 -n 10

python3 relocation.py -s 0 -n 10 -l <limit> -c
```

Limit works if it is higher than the max_va value so :

Limit = max_va + 1

3)
```sh
python3 relocation.py -s 1 -n 10 -l 100

python3 relocation.py -s 1 -n 10 -l 100 -b <base> -c
```

Base = pyhsical adress - limit

4)
```sh
python3 relocation.py -a 16k -p 64k -s 1 -c
python3 relocation.py -a 1m -p 32m -s 0 -n 10 -c
python3 relocation.py -a 64k -p 1m -s 1 -n 10 -l <limit> -b <base> -c
```

5)
```sh
for s in 0 1 2; do
  for l in 0 128 256 384 512 640 768 896 1024; do
    valid=$(python3 relocation.py -a 1k -p 16k -n 1000 -s $s -l $l -c | grep -c "VALID")
    echo "seed=$s limit=$l valid=$valid/1000"
  done
done
```

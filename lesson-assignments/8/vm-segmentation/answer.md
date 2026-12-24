Note: Run all commands from lesson-assignments/8/vm-segmentation/.
      Run without -c first to compute translations by hand, then add -c to verify.

================================================================================
HOW SEGMENTATION WORKS (segmentation.py)
================================================================================

The virtual address space is split in half by the top bit of the VA:

  - Segment 0 (VA < asize / 2)  : Code & heap; grows POSITIVE (from 0 upward).
                                  b0 is the bottom physical address of seg 0.
                                  Valid iff 0 <= VA < l0.

  - Segment 1 (VA >= asize / 2) : Stack; grows NEGATIVE (from asize - 1 down).
                                  b1 (-B) is the TOP physical address of seg 1.
                                  Valid iff asize - l1 <= VA < asize.

  - asize : Total virtual address space size (default 1k = 1024).
            Max limit per segment is asize / 2.

  - psize : Total physical memory size (default 16k = 16384).
            Segments must fit in RAM and must not overlap.

Defaults: asize = 1k (1024), psize = 16k (16384), num = 5.

================================================================================
FORMULAS
================================================================================

  Seg 0 (VA < asize / 2)   : Valid iff 0 <= VA < l0  ==>  PA = b0 + VA
                             Physical range: [b0, b0 + l0)

  Seg 1 (VA >= asize / 2)  : neg_offset = VA - asize
                             Valid iff asize - l1 <= VA < asize  (|neg_offset| <= l1)
                             PA = b1 + (VA - asize)
                             Physical range: [b1 - l1, b1)

  Boundary VAs             : Highest legal Seg 0 = l0 - 1
                             Lowest legal Seg 1  = asize - l1
                             Lowest illegal VA   = l0
                             Highest illegal VA  = asize - l1 - 1

  RAM & overlap checks     : b0 + l0 <= psize, b1 <= psize, b1 - l1 >= 0
                             [b0, b0 + l0) and [b1 - l1, b1) must not overlap

  Valid VA fraction        : P(valid) = (l0 + l1) / asize

================================================================================
FLAGS REFERENCE (segmentation.py)
================================================================================

  Flag  Long Flag      Default  What It Does
  ----  -------------  -------  ------------------------------------------------
  -s    --seed         0        Random seed for segments and virtual addresses
  -A    --addresses    -1       Comma-separated VAs to translate (-1 = random)
  -a    --asize        1k       Virtual address space size (supports k, m, g)
  -p    --physmem      16k      Physical memory size (k, m, g; > asize, or > 2*asize if random bases)
  -n    --numaddrs     5        Number of random virtual addresses to generate
  -b    --b0           -1       Segment 0 base register (grows positive; -1 = random)
  -l    --l0           -1       Segment 0 limit register (<= asize/2; -1 = random)
  -B    --b1           -1       Segment 1 base register (top PA, grows negative; -1 = random)
  -L    --l1           -1       Segment 1 limit register (<= asize/2; -1 = random)
  -c    (none)         False    Compute and print PAs / segmentation violations

================================================================================

1)
```sh
python3 segmentation.py -a 128 -p 512 -b 0 -l 20 -B 512 -L 20 -s 0 -c
python3 segmentation.py -a 128 -p 512 -b 0 -l 20 -B 512 -L 20 -s 1 -c
python3 segmentation.py -a 128 -p 512 -b 0 -l 20 -B 512 -L 20 -s 2 -c
```

2)
```sh
python3 segmentation.py -a 128 -p 512 -b 0 -l 20 -B 512 -L 20 -A <addresses> -c
```
Minumum is a - l1 and max is a

3)
```sh
python3 segmentation.py -a 16 -p 128 -A 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 --b0 0 --l0 2 --b1 8 --l1 2 -c
```

4)
Limit is the most important. We would need l0+l1 to be 90 of a

5)
Limit is 0

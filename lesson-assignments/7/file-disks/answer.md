> Note: Run all commands from `lesson-assignments/7/file-disks/`. Replace `-c` with `-G` whenever you want the graphical animator.

## Formulas & Default Disk Values

## Flags Reference (`disk.py`)

| Flag | Long Flag | Default | What It Does |
| --- | --- | --- | --- |
| `-s` | `--seed` | `0` | Random seed for generating requests |
| `-a` | `--addr` | `-1` | Comma-separated request list (`-1` = generate random requests via `-A`) |
| `-A` | `--addrDesc` | `5,-1,0` | Random request spec `num,max,min` (`max=-1` = highest block) |
| `-S` | `--seekSpeed` | `1` | Seek speed in distance units/time (must divide evenly into `40`) |
| `-R` | `--rotSpeed` | `1` | Rotation speed in degrees/time |
| `-p` | `--policy` | `FIFO` | Scheduling policy: `FIFO`, `SSTF`, `SATF`, or `BSATF` |
| `-w` | `--schedWindow` | `-1` | Scheduling window size (`-1` = entire queue) |
| `-o` | `--skewOffset` | `0` | Track skew offset (in blocks per track) |
| `-z` | `--zoning` | `30,30,30` | Angular width (degrees) per block on `outer,middle,inner` tracks |
| `-G` | `--graphics` | `False` | Enable graphical animator (`s` start, `p` pause, `q` quit; implies `-c`) |
| `-l` | `--lateAddr` | `-1` | Comma-separated late-arriving requests (`-1` = use `-L`) |
| `-L` | `--lateAddrDesc` | `0,-1,0` | Late random request spec `num,max,min` |
| `-c` | `--compute` | `False` | Compute and print per-block seek, rotate, transfer, and total times |

---

1)
  Nothin here

2)
  Seek just changes how much distance the thing covers in a time second so increasing it will
  decrease overall time and decreasing will increase it

3)
  Increasing rotate speed will decrease time and decrasing it will increase pretty simple BUT
since seek speed is still relatively short there is a chance that it can increase due to us landing further
from our goal

4)
```sh
python3 disk.py -a 7,30,8 -p SSTF -c
```
Will go for 7830 which will decrease overall time as we wont waste SEEK time. BUT there is a world where
we luck out and us going out of spin lands directly on 8 and get a faster time but most of the time SSTF is 
faster IF jumping between disks too much

5)
```sh
# Request set where SATF beats SSTF:
python3 disk.py -a 5,20 -p SSTF -c
python3 disk.py -a 5,20 -p SATF -c
```

Mostly they perform identically, but on something like 5,20 where the 5 is behind the needle and 20 is after SSTF will go for 5-20 which will waste a cycle essentially but SATF will go for 20 then 5

6)
When `-a 10,11,12,13` runs with `-o 0`, seeking from Track 0 (`11`) to Track 1 (`12`) takes `40` time units (`40°` of spin), which rotates past the start of `12` and forces almost a full wasted revolution (`Rotate = 320`, `Total = 585`). Track skew (`-o`) shifts inner-track block positions forward so `12` arrives right after the seek finishes:
- Optimal skew at default `-S 1`: **`-o 2`** (`Total = 285`)
- Optimal skew at `-S 2` and `-S 4`: **`-o 1`** (`Total = 255`)
- **General formula:** `skew = ceil((T_seek_1_track * R) / Z) = ceil((40 * R) / (S * Z)) = ceil(T_seek_1_track / T_transfer_1_sector)`

```sh
python3 disk.py -a 10,11,12,13 -c
python3 disk.py -a 10,11,12,13 -o 2 -c
python3 disk.py -a 10,11,12,13 -S 2 -o 1 -c
python3 disk.py -a 10,11,12,13 -S 4 -o 1 -c
```
7)
```sh
python3 disk.py -z 10,20,30 -a -1 -A 5,-1,0 -s 0 -c
python3 disk.py -z 10,20,30 -a -1 -A 5,-1,0 -s 1 -c
python3 disk.py -z 10,20,30 -a -1 -A 5,-1,0 -s 2 -c
```

8)
```sh
# Vary scheduling window (-w) with SATF (repeat with different -s seeds):
for w in 1 2 4 8 16 32 64 128 256 512 1000; do
  python3 disk.py -a -1 -A 1000,-1,0 -p SATF -w $w -s 0 -c
done

# Compare policies when scheduling window is 1:
python3 disk.py -a -1 -A 1000,-1,0 -p FIFO -w 1 -s 0 -c
python3 disk.py -a -1 -A 1000,-1,0 -p SSTF -w 1 -s 0 -c
python3 disk.py -a -1 -A 1000,-1,0 -p SATF -w 1 -s 0 -c
```

- **Total time vs. scheduling window (`-A 1000,-1,0`, `SATF`):**
  - `w = 1`: `220125` (s=0), `219195` (s=1), `229815` (s=2)
  - `w = 4`: `100965` (s=0), `102315` (s=1), `101775` (s=2)
  - `w = 16`: `52395` (s=0), `53655` (s=1), `52605` (s=2)
  - `w = 64`: `37635` (s=0), `38985` (s=1), `36645` (s=2)
  - `w = 128`: `36195` (s=0), `35835` (s=1), `35565` (s=2)
  - `w = 256 / 512 / 1000`: **`35475` (s=0), `35835` (s=1), `35475` (s=2)** (plateaus!)
- **Window needed to maximize performance:** Most gains happen by `w = 32–64`, and performance reaches its exact maximum around **`w ≈ 128–256`** (well before `1000`, since 1000 random requests across only 36 sectors heavily duplicate every block).
- **When `w = 1`, does policy matter?** **No.** With a window of `1`, the scheduler can only see the single next request in the queue, so `FIFO`, `SSTF`, and `SATF` all behave identically (`Total = 220125` on seed `0`).

9)

BSATF leads to the result of waitng for an entire window to finish to move on 
which leads to no starvation. This could lead to performance loss over SATF but
the ability of preventing starvation is a good tradeoff

```sh
python3 disk.py -a 30,7,8,9,10,11,0,1,2,3,4,5,6,7,8,9 -p SATF -c
python3 disk.py -a 30,7,8,9,10,11,0,1,2,3,4,5,6,7,8,9 -p BSATF -w 4 -c
```

10)
For `-a 7,21,8`, greedy policies (`SATF` and `SSTF`) pick the closest request first (`7 → 8 → 21`), which makes the head finish `8` just as `21` passes, forcing a `320`-unit rotational wait (`Total = 465`). Skipping `7` initially to serve `21 → 7 → 8` instead avoids missing `21` and finishes in `Total = 435` (30 time units faster), proving greedy is not always globally optimal.

```sh
python3 disk.py -a 7,21,8 -p SATF -c
python3 disk.py -a 7,21,8 -p SSTF -c

# Non-greedy optimal ordering (verified with FIFO):
python3 disk.py -a 21,7,8 -p FIFO -c
```

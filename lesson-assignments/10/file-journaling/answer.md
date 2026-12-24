# file-journaling (`fsck.py`)

1) Run with `-D` (no corruption) and determine which files and directories exist. Verify with `-p`. Try seeds `-s 1`, `2`, `3`:
```sh
python fsck.py -D
python fsck.py -D -s 1
python fsck.py -D -s 2
python fsck.py -D -s 3
```

2) Run with `-S 1`. What inconsistency is introduced? How would a real repair tool fix it? (Check with `-c`.)
```sh
python fsck.py -S 1
```

3) Run with `-S 3` and `-S 19`. What inconsistency do you see, and what is different between the two cases?
```sh
python fsck.py -S 3
python fsck.py -S 19
```
4) Run with `-S 5` (how hard to fix automatically?), then `-S 38` (harder/possible to detect?), then `-S 642` (detectable? how to fix?):
```sh
python fsck.py -S 5
python fsck.py -S 38
python fsck.py -S 642
```

5) Run with `-S 6` and `-S 13`. What inconsistency do you see? What is the difference across the two cases, and what should the repair tool do?
```sh
python fsck.py -S 6
python fsck.py -S 13
```
6) Run with `-S 9`. What inconsistency do you see? Which piece of information should a repair tool trust?
```sh
python fsck.py -S 9
```
7) Run with `-S 15`. What inconsistency do you see? What can a repair tool do, and if no repair is possible, how much data is lost?
```sh
python fsck.py -S 15
```
8) Run with `-S 10`. What inconsistency do you see? Is there redundancy in the file system structure that can help a repair?
```sh
python fsck.py -S 10
```
9) Run with `-S 16` and `-S 20`. What inconsistency do you see? How should the repair tool fix the problem?
```sh
python fsck.py -S 16
python fsck.py -S 20
```


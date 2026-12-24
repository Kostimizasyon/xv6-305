# vm-paging

1) Compute page-table sizes as address space grows and as page size grows. Why not use big pages in general?
```sh
python paging-linear-translate.py -P 1k -a 1m -p 512m -v -n 0
python paging-linear-translate.py -P 1k -a 2m -p 512m -v -n 0
python paging-linear-translate.py -P 1k -a 4m -p 512m -v -n 0

python paging-linear-translate.py -P 1k -a 1m -p 512m -v -n 0
python paging-linear-translate.py -P 2k -a 1m -p 512m -v -n 0
python paging-linear-translate.py -P 4k -a 1m -p 512m -v -n 0
```




2) Do the translations. What happens as you increase `-u` (percentage of allocated pages)?
```sh
python paging-linear-translate.py -P 1k -a 16k -p 32k -v -u 0
python paging-linear-translate.py -P 1k -a 16k -p 32k -v -u 25
python paging-linear-translate.py -P 1k -a 16k -p 32k -v -u 50
python paging-linear-translate.py -P 1k -a 16k -p 32k -v -u 75
python paging-linear-translate.py -P 1k -a 16k -p 32k -v -u 100
```

Decimal % 1024 == VA page count. if that page is valid it is valid.


3) Do the translations. Which of these parameter combinations are unrealistic and why?
```sh
python paging-linear-translate.py -P 8 -a 32 -p 1024 -v -s 1
python paging-linear-translate.py -P 8k -a 32k -p 1m -v -s 2
python paging-linear-translate.py -P 1m -a 256m -p 512m -v -s 3
```

All are unrealistic, first two because WAYYY to much physical adress allocation 
and third because wayyyy too less pages


4) Find the limits where the program doesn't work anymore (e.g., address-space size bigger than physical memory).
```sh
python paging-linear-translate.py -P 4k -a 64k -p 32k
```

-P > -a
-a > -p




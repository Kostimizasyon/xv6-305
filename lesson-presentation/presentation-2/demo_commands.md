# Before Presentation (Prep)

Go to the xv6 source directory:
```sh
cd /home/gumusbulut/lessons/SENG305/lesson-project/src
```

Clean rebuild (only needed if you edited code):
```sh
make clean && make && make fs.img
```

# Task 3 Demo (Kernel Threads & Ticket Lock)

Boot xv6 with 4 CPUs (multi-socket flag required on Arch SeaBIOS so cpu0-cpu3 all start):
```sh
qemu-system-i386 -nographic -drive file=fs.img,index=1,media=disk,format=raw -drive file=xv6.img,index=0,media=disk,format=raw -smp cpus=4,sockets=4,cores=1 -m 512
```

Inside the xv6 shell, run threadtest:
```sh
threadtest
```

Expected output:
```text
without lock: counter = <less than 400000> (expected 400000)
with lock   : counter = 400000 (expected 400000)
PASS
```

# Task 4 Demo (Virtual Memory: Page 0 & mprotect/munprotect)

You can keep using the same xv6 shell, or start a fresh 1-CPU session:
```sh
make qemu-nox
```

Inside the xv6 shell, run vmtest:
```sh
vmtest
```

Expected output:
```text
[1] trap 14 err 4 ... addr 0x0--kill proc   (parent survives)
[2] PASS: write(1, 0, 4) returned -1
[3] PASS: all invalid calls returned -1
[4] PASS: read after mprotect succeeded (*page == 42)
    trap 14 err 7 ... addr 0x4000--kill proc (child write on inherited RO page)
    PASS: write after munprotect succeeded (*page == 77)
vm_test complete.
```

Then run forktest to show relinked binaries and copyuvm work under heavy forking:
```sh
forktest
```

Expected output:
```text
fork test
fork test OK
```

# Exiting QEMU

Press Ctrl+a, release both keys, then press x.

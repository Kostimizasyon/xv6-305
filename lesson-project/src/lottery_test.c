#include "types.h"
#include "stat.h"
#include "user.h"
#include "param.h"
#include "pstat.h"

// Values from the solution example (total = 100):
// J0 = 35, J1 = 25, J2 = 40, stuck ticket FIXED_TICKET = 10
// Rigged build: TICK_LIMIT = 15, PUNISHMENT = 10, floor of 1 ticket

void spin() {

    // no optimizations for you mr gcc
    volatile int x = 0;

    while (1) {
        x = x + 1;
    }
}

int main(int argc, char *argv[]) {

    int tickets[3] = {35, 25, 40};

    int pids[3];

    struct pstat st;

    // Give parent high tickets so it can always wake up and log immediately
    settickets(100);

    // fork to create new instances
    for (int i = 0; i < 3; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            // set the tickets of the child
            settickets(tickets[i]);
            spin(); // Infinite CPU work
        }
    }

    printf(1, "time,J0_ticks,J1_ticks,J2_ticks,J0_tickets,J1_tickets,J2_tickets\n");

    // Sample 50 times, sleeping 10 ticks between each sample
    for (int t = 1; t <= 50; t++) {
        sleep(10); // Sleep for 10 timer ticks
        if (getpinfo(&st) != 0) {
            printf(1, "getpinfo failed\n");
            break;
        }

        int ticks[3] = {0, 0, 0};
        int held[3] = {0, 0, 0};

        for (int j = 0; j < NPROC; j++) {
            if (!st.inuse[j])
                continue;
            for (int k = 0; k < 3; k++) {
                if (st.pid[j] == pids[k]) {
                    ticks[k] = st.ticks[j];
                    held[k] = st.tickets[j];
                }
            }
        }

        printf(1, "%d,%d,%d,%d,%d,%d,%d\n", t * 10,
               ticks[0], ticks[1], ticks[2],
               held[0], held[1], held[2]);
    }

    // Clean up children
    for (int i = 0; i < 3; i++) {
        kill(pids[i]);
        wait();
    }

    exit();
}

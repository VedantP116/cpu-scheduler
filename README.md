# CPU Scheduler in C

I implemented three CPU scheduling algorithms for my Operating Systems coursework at Royal Holloway. The simulator runs the same workload under different scheduling policies so their effect on waiting time and turnaround time can be compared.

## My contribution

I implemented the scheduling and statistics functions in `template_functions.c`. First Come First Served selects the oldest waiting process. Shortest Job First selects the process with the least remaining work and breaks ties by arrival time. Round Robin gives each process up to three time units per turn and queues unfinished work for another turn.

My statistics function reads the execution log and calculates average turnaround time, average waiting time and total CPU idle time. The university supplied the function templates, simulation driver (`main.c`), utilities (`utils.c`) and test suite (`test.sh`).

## Run locally

From the repository directory on Linux or WSL, using GCC and Bash:

```bash
gcc -Wall -Werror -Wpedantic -o scheduler main.c
printf '5\n3\n7\n' > example.txt
./scheduler example.txt FCFS
```

Use `SJF` or `RR` in place of `FCFS` to compare policies. The simulator writes its execution log to `output.txt`.

## Run the supplied tests

```bash
bash test.sh
```

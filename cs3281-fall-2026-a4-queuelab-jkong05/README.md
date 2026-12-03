# Queueing/Scheduling Lab (QueueLab)

`queuesim` is a small discrete-event simulator of a single CPU with a queue
of jobs. A scheduler is a C file that plugs into it and decides which job
runs when. The supplied `fifo_sched.c` is one such scheduler; in this lab
you write more of them and compare how they behave.

The assignment (the tasks, the rules your schedulers must follow, what to
hand in, and how it is graded) is in the lab handout, `queuelab.pdf`,
provided on Brightspace. It also describes the files in this
repository, the workload and output formats, and the tools.

## Build and run the supplied FIFO example

```
make
./queuesim fifo_sched workloads/example.txt
```

`./queuesim` with no arguments lists the schedulers compiled in.

## When you are debugging a scheduler

```
./queuesim fifo_sched workloads/example.txt singlestep
```

pauses before each event and shows the event queue, the job queue, and the
running job.

## When you do the evaluation task

```
./tools/run_eval.sh
```

runs the handout's evaluation matrix (from this directory, after `make`)
and prints the table to put in `RESULTS`.

## Attribution

Copyright (c) 2022 Peter Dinda, Branden Ghena.
Copyright (c) 2026 Mohammad Kavousi.
Original Queuesim tool is Copyright (c) 2005 Peter Dinda.

This lab was originally developed by Peter Dinda and colleagues at
Northwestern University, and is used here with adaptation.

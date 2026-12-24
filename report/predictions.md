# MiniJudge Performance Predictions

## Group A: Queue and Workers

With queue capacity 1, producers must block
when the queue is full. No feasible submission
should be lost or processed twice.

For light.csv, judging takes 20 ms per job.
With three slots, theoretical throughput is:

Workers=1: 50 jobs/s
Workers=4: 150 jobs/s
Workers=8: 150 jobs/s

Increasing workers beyond slot capacity should
mainly increase resource waiting time.

## Group B: Multiple Resources

Increasing GPU capacity from 1 to 2 is expected
to increase throughput and reduce resource waiting.

Increasing CPU capacity from 8 to 16 while GPU
capacity remains 1 should have limited benefit
if GPU is the bottleneck.

In mixed.csv, heavy submissions are expected
to experience more resource waiting than light
submissions, although allocation fairness is
not guaranteed.

## Group C: Readers and Writers

Global locking permits only one active reader.

RW locking permits concurrent readers while
maintaining exclusive writer access.

With six readers and read-ms=15, RW locking
is expected to reduce writer waiting time.

With read-ms=0, the performance difference
between locking strategies may be smaller.

Both strategies must maintain zero bad reads.

## Methodological Note

Preliminary development benchmarks were performed
before this document was written.

These theoretical expectations are documented
before the final formal benchmark series and
are not claimed to be blind predictions.

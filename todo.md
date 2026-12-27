# Keeping the promise of the preface

The preface promises three things:

- **P1.** For each mechanism we say *why* it works, with a proof or a measurement.
- **P2.** If it is a measurement, then the program is in `code/`.
- **P3.** Where the real code is more complicated than the idea, we say what we simplified.

Each measurement should state the machine, the kernel, and the compiler flags, and give
the command that repeats it.

## Where we are

| Chapter | Proof | Measurement | Says what is simplified |
|---|---|---|---|
| 1 Introduction | not needed | not needed | not needed |
| 2 Dynamic memory | gluing, fragmentation, free blocks | memory, time | yes |
| 3 Virtual memory | Clock cost, page table size | first touch, TLB, page table, files | yes |
| 4 Caching | MIN, FIFO and LRU, monotone LRU | cache effects, order of visits | yes |
| 5 Using files | model of copying | copying, printing | yes |
| 6 Implementing files | file size, journaling | page cache, `fsync`, crashes | yes |
| 7 Network basics | links versus failures | pigeons vs `curl`, message size | yes |
| 8 Network internals | routing, stop-and-wait | link failure, lossy channel | yes |
| 9 Processes and threads | mutex, race, lock order | race, `fork`, mutex | yes |
| 10 Schedulers | utilisation | context switch, fairness, affinity | yes |
| 11 Web server (draft) | uses lock order from Ch. 9 | throughput, silent client | yes |

## By chapter

### 2 Dynamic memory
Done on 2026-12-27: proof that free blocks do not touch, Knuth's argument that there are
half as many free blocks as used ones, and that no policy avoids fragmentation;
measurements of memory and time (`fit.c`); a comparison with glibc.
- [ ] Why does best fit lose to first fit for skewed sizes? The text says we don't know.
- [ ] P2: use sizes and lifetimes recorded from a real program, rather than random ones.

### 3 Virtual memory
Done on 2026-12-26 and 2026-12-27: page faults, page replacement; real page tables and how
big they are (`pagetable.c`); the cost of a TLB miss (`tlb.c`); files in memory
(`mapfile.c`); how frames are allocated.
- [ ] Thrashing is described, but not measured, because the measurement would make the
      computer unusable for a while.

### 4 Caching
Done on 2026-12-26: setup and new plots for the first measurement, with and without
optimisations; proof that FIFO and LRU are almost optimal; shorter proofs for MIN and for
the monotonicity of LRU; what the model leaves out.
- [ ] P1, measurement: separate the effect of TLB faults from that of prefetching.
- [ ] Say more about real caches: levels, sizes, sharing between cores.

### 5 Using file systems
Done on 2026-12-26: buffer size, with a model that predicts it; `printf` versus `write`;
what is simplified about permissions and `select`.
- [ ] P1, measurement: `select` versus `epoll` with many idle connections.
- [ ] The model is too optimistic around 4096 bytes. Find out why.
- [ ] The GFS part has old numbers, and hand-numbered references.

### 6 Implementing file systems
Done on 2026-12-27: how an inode finds its blocks, and the maximum file size; the page
cache (`reread.c`); journaling, with a proof and an exhaustive simulation (`crash.c`); the
excerpts compared with Linux 7.4.
- [ ] Old TODOs in the GFS section: what the master does, garbage collection, how data moves.
- [ ] P3: how ext4 describes consecutive blocks (extents) is mentioned, not explained.

### 7 Network basics
Done on 2026-12-27: new measurements for DBLP, next to those from 2017; when latency matters
and when bandwidth does; how many links a reliable network needs; how the size of messages
affects TCP (`throughput.c`).
- [ ] Old TODOs: draw the three pictures in TikZ.

### 8 Network internals
Done on 2026-12-27: relaxation terminates; how fast distributed routing converges, with a
simulation (`routing.py`); stop-and-wait, with a proof and an experiment (`reliable.c`).
- [ ] P1, measurement: how the window grows in real TCP (`ss -ti`), with an artificial delay
      (`tc netem` needs root).
- [ ] Old TODOs: draw the IPv6 header in TikZ; start the link state part with examples.

### 9 Processes and threads
Done on 2026-12-26: measurements of the race, `fork` versus threads, and mutexes; proofs
for the mutex, the worst race, and lock ordering; `while` around condition variables.
- [ ] P1: the *Processes* section has no proof or measurement. Candidate: throughput of a
      pipe versus a message queue versus shared memory, which would back the claim that
      communication is more expensive between processes than between threads.
- [ ] P2: `pgrep.c` is only mentioned. Explain it, or drop it.

### 10 Schedulers
Done on 2026-12-27: proof of the utilisation criterion, with its assumptions; the timer
interrupt; the cost of a context switch (`switch.c`); how fair Linux is (`share.c`); the
effect of affinity (`affinity.c`); how CFS and EEVDF really work.
- [ ] Old TODOs: whether round robin is optional, and which chunks of code are defined.

### 11 Web server
- [ ] Wait for Radu's review.
- [ ] P1: find the bottleneck beyond 4 workers, or keep it as an exercise on purpose.

## Suggested order

1. ~~Chapter 9~~
2. ~~Chapter 5~~
3. ~~Chapter 4~~
4. ~~Chapter 2~~
5. ~~Chapter 10~~
6. ~~Chapter 6~~
7. ~~Chapter 8~~
8. ~~Chapter 7~~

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
| 2 Dynamic memory | no | no | partly |
| 3 Virtual memory | Clock cost | first touch, replacement | partly |
| 4 Caching | MIN, LRU | cache effects, no setup given | yes |
| 5 Using files | no | no | no |
| 6 Implementing files | no | no | partly |
| 7 Network basics | no | pigeons vs `curl` | partly |
| 8 Network internals | routing | no | partly |
| 9 Processes and threads | no | the race, no numbers shown | no |
| 10 Schedulers | half of one | simulations only | yes |
| 11 Web server (draft) | lock order | throughput, silent client | yes |

## By chapter

### 2 Dynamic memory
- [ ] P1, proof: after `free` with gluing, no two free blocks touch. Same for buddies.
- [ ] P1, measurement: fragmentation of first fit, best fit, and buddy on random
      sequences of `malloc` and `free`. This also settles the claim that the buddy system
      "tends to have much lower external fragmentation", which the example contradicts.
- [ ] P2: `p2.c` implements first fit; add best fit and buddy.
- [ ] P3: compare with what glibc does (bins, `mmap` for big blocks, threads). Say that
      requiring a block of size n+3 rejects exact fits, and why we accept that.

### 3 Virtual memory
- [ ] P1, measurement: the cost of a TLB miss (one access per page, more and more pages).
- [ ] P3: the example has three levels of 12 bits; x86-64 has four levels of 9 bits
      (five on some machines).
- [ ] Old TODOs: standard areas picture, file-backed areas, page allocation.

### 4 Caching
- [ ] P1, proof: `th:fifo-lru-almost-optimal` is stated without a proof.
- [ ] P1: simplify the proofs for MIN and for the LRU suffix lemma (old TODOs).
- [ ] P2: state machine and flags for the first plot, and explain the drop from K=1 to
      K=2, which depends on the flags (see `revision-notes.md`).
- [ ] P3: hardware caches have several levels and prefetch; the model has one level and
      does not. Prefetching may affect the plot. Check before claiming it.

### 5 Using file systems
- [ ] P1, measurement: copy a file with buffers of 1 B, 16 B, ..., 1 MiB. It shows what a
      system call costs. `copy.c` needs the buffer size as an argument.
- [ ] P1, measurement: `printf` versus `write`, for many short strings.
- [ ] P3: the permission check ignores root, ACLs, and capabilities. `select` is limited
      to 1024 descriptors; mention `poll` and `epoll`.

### 6 Implementing file systems
- [ ] Missing mechanism: how an inode finds its data blocks. Then P1, proof: the maximum
      file size for MINIX, by counting.
- [ ] Missing mechanism: crash consistency. P1: argue why journaling survives a crash at
      any moment.
- [ ] P1, measurement: reading a file for the first and for the second time (page cache).
- [ ] P3: the excerpts are from Linux 4.2. Compare with a current kernel, and say what was
      left out.

### 7 Network basics
- [ ] P1, measurement: redo the `curl` and `ping` numbers, which are from 2017 or earlier.
- [ ] P1, measurement: throughput against message size on the loopback interface.
- [ ] P1, proof: the relation between minimum cut and the number of link failures.
- [ ] P2: say how to run `miniserver.c` and `miniclient.c`.

### 8 Network internals
- [ ] Missing mechanism: how TCP turns an unreliable channel into a reliable one. P1,
      proof: stop-and-wait delivers each message once and in order.
- [ ] P1, proof: termination of relaxation (now an exercise), and the convergence claim
      marked "check this a bit more carefully".
- [ ] P1 and P2, measurement: simulate the distributed algorithm, count the messages until
      it converges, and show what happens when a link fails.
- [ ] P3: say how OSPF differs from the sketch (areas, for example).

### 9 Processes and threads
- [ ] P1, measurement: show how often the race loses an update, for increasing numbers of
      threads and iterations.
- [ ] P1, measurement: `fork` versus `pthread_create`, and the cost of a mutex with and
      without contention.
- [ ] P1, proof: a mutex makes the counter correct.
- [ ] Deadlock is first defined in Ch. 11. Consider moving it here, with the theorem.
- [ ] Condition variables need the `while` loop here too, not only in Ch. 11.
- [ ] P3: the race does not need an interruption when there are several cores. Mention
      that data races are undefined behaviour in C, and that memory models exist.

### 10 Schedulers
- [ ] Missing mechanism: the timer interrupt, and what a context switch does.
- [ ] P1, proof: the utilisation criterion. State the assumptions, and prove or drop "a
      periodic schedule exists".
- [ ] P1, measurement: the cost of a context switch; `affinity.c`, whose results the text
      does not show.
- [ ] P3: CFS in the text sets the virtual time of a new thread to the real time. Say how
      the real one differs, and that EEVDF has replaced it.

### 11 Web server
- [ ] Wait for Radu's review.
- [ ] P1: find the bottleneck beyond 4 workers, or keep it as an exercise on purpose.

## Suggested order

1. Chapter 9, because the web server depends on it.
2. Chapter 5, which needs only two small experiments.
3. Chapter 4, the missing proof and the missing setup.
4. Chapters 2, 10, 6, 8, 7.

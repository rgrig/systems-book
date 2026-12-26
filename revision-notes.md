# Revision notes

Started 2026-12-26, from a read-through of all eleven chapters at commit `ee5bded`.

## Decisions

- **Audience.** The draft was written for a small cohort at Kent, where the course
  was last taught in 2019. The revived book is for a wider audience.
- **What the book is.** Short, with proofs and measurements. This is also its reason
  to exist next to good free textbooks such as *Operating Systems: Three Easy Pieces*.
- **Reader.** Can already program, is comfortable with a short proof, and has never
  looked below the standard library. See `preface.tex`.
- **Bitcoin is cut.** The chapter is in the git history, up to commit `3539734`.
- **Title.** *Below the Standard Library: A short book on operating systems, with proofs
  and measurements*. Two web searches on 2026-12-26 found no book with this title.
- **Voice.** Radu's voice stays. Revisions change what is wrong, missing, or dated;
  they do not smooth out the prose.

## What works, and should survive

- Pairing chapters: first how to use an abstraction, then how it is built.
- Carrying one example through several mechanisms (the five threads in the scheduler
  chapter, the 10-cell memory in the `malloc` chapter), and the pigeons.
- The caching chapter, which goes from a puzzling measurement to a model to theorems.
  It is the closest to "short, with proofs and measurements", so it is the pattern
  for the others: puzzle, model, mechanism, argument, experiment.

## Main issues

1. **Identity** (settled, see above). The old title, *Operating Systems Concepts*, was close to
   Silberschatz's *Operating System Concepts*, and it does not describe the content,
   which includes GFS, routing, and Bitcoin. The README ("a tour through concepts
   necessary to understand how modern computer systems are built") is closer.
2. **The unifying thread disappears.** Chapter 1 promises to teach abstraction by
   example, but later chapters rarely return to it. Recurring ideas go unremarked:
   caching (TLB, dcache, page cache), free lists (`malloc`, disk blocks), optimistic
   versus pessimistic concurrency (GFS append, mutexes).
3. **Gaps in the core material.**
   - Kernel entry: system calls, interrupts, the timer that makes pre-emption possible.
   - Files: how an inode finds its data blocks; crash consistency.
   - Concurrency: deadlock; condition variables with the `while (!condition)` loop.
   - Networks: how TCP achieves reliability; congestion control.
4. **Uneven level.** The reader is told what a `.h` file is, then meets an exchange
   argument for the optimality of MIN. State the prerequisites, and mark optional
   parts consistently.
5. **The book needs an ending.** Bitcoin was a weak one, and is now cut. The new last
   chapter, on a small web server, is a draft that Radu has not reviewed.

## Errors fixed on 2026-12-26

From the original list:

- Ch. 1: Linux is not the basis of iOS and macOS.
- Ch. 2: last fragmentation value (0.14); the two gluings happen on `free(6)`.
- Ch. 4: the size of an LRU cache's content depends on *distinct* references; the proof
  of the inclusion lemma is now spelled out.
- Ch. 5: the write, copy, and `select` loops handle errors.
- Ch. 7: communication between networks is routing; NAT and port forwarding are now
  explained separately.
- Ch. 8: a node is not its own neighbour and costs are positive, without which the
  distance equation says nothing; added the missing argument that the algorithm
  computes the distances.
- Ch. 9: `SIGKILL` cannot be handled; the race demo prints `counter`.
- Ch. 10: speed 1/2, not 1/3.
- Ch. 11: 0.01, not 0.001; the hardness exercise was backwards.

Smaller ones, found along the way:

- Ch. 2: dynamic storage allocation is in TAOCP Volume 1, not 2.
- Ch. 3: wrong definition of a dirty page; maximum versus actual physical memory;
  a dangling "[4]".
- Ch. 6: names that do not match the kernel (`s_imap_blocks`, `minix_super_block`,
  `sb_bread`, `MINIX_ROOT_INO`, `/proc/filesystems`).
- Ch. 7: 8640 s is thousands of seconds, not tens of thousands.
- Ch. 9: "creating a process is cheap" should say thread.
- Ch. 10: schedules misnumbered; schedules 1 and 3 are tied; `B:1` should be `B:2`.
- Ch. 11: the RSA argument skipped the case in which p divides m.

## Still to check

- Ch. 2 says that the buddy system "tends to have much lower external fragmentation".
  The chapter's own example does not show it. Needs a source, a measurement, or a
  weaker claim.
- Ch. 2: requiring a free block of size at least n+3 rejects exact fits.
- Ch. 9: the race is explained by a thread being interrupted. On several cores it
  happens without any interruption.
- Ch. 10: "schedulable if and only if total utilisation is at most N" needs its
  assumptions stated.
- Kernel code was written against Linux 4.x and has not been compared with a current
  kernel. CFS is no longer the default fair scheduler (EEVDF is).

## Housekeeping

- The accompanying programs are now in `code/`, copied from `../co527-opsys/code`.
  Fixed since: endless loops on write errors (`copy.c`, `p1.c`), `FD_ISSET` on -1
  (`counter.c`, and the snippet in Ch. 5), reading from all children (`procs.c`), and
  10 repetitions after a warm-up pass instead of 1000 (`p3.c`).
- Ch. 4: state the machine and compiler flags for the measurement. With `gcc -O2` on an
  i7-1260P the shape matches the book (24% drop from K=1 to K=2, then flat up to 16).
  With `-O0` there is no plateau until about K=8, because the loop itself dominates.
- "Lecture", "module", "last time", and references to Kent should go.
- Citations: move the hand-numbered lists to BibTeX.
- Several figures are photos of hand drawings, marked TODO for TikZ.
- Many exercises are "read this man page". Prefer predict, measure, explain.
- No `.gitignore` for the LaTeX build files.

## Proposed order

1. ~~Fix the errors.~~
2. ~~Bring the code into the repository, so that measurements can be repeated.~~
3. ~~Agree on the preface and on a title.~~
4. ~~Fill the virtual memory gap~~, then the concurrency gap.
5. Revise the other chapters to follow the caching pattern. Details in `todo.md`.

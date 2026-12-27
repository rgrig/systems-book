# For Radu

- [ ] Look at *Operating Systems: Three Easy Pieces*
      (<https://pages.cs.wisc.edu/~remzi/OSTEP/>) and decide whether you like it.
      `preface.tex` says, in your voice, that it is one of the very good books. If you
      disagree, change that sentence before the book goes public.
- [ ] Review the draft of the last chapter, `10-web-server.tex`, and its program,
      `code/server/server.c`. Things to check in particular:
  - the voice, especially "I would not trust it with the whole Internet", "I would have
    hoped for more from the cache", "I did not find out what it is", and the closing
    section, *Looking Down*;
  - the measurements, which were run on your computer but not by you.
- [ ] Review the new sections of `02-virtual-memory.tex`: *A Page Fault, Step by Step*
      and *Page Replacement*. The measurements there have the same status.
- [ ] Review the *Threads* section of `08-multiprocessing.tex`, most of which is new or
      reworked: races, mutexes, deadlock, condition variables. The proof that two racing
      threads can end at 2 is a known puzzle; add a reference if you have one.
- [ ] Review the new parts of `04-file-use.tex`: *How big should the buffer be?*, *What is
      the high-level interface good for?*, and the paragraphs on permissions and `epoll`.
- [ ] Decide on terminology: Ch. 5 calls one thread per file "asynchronous I/O
      multiplexing". Usually, "asynchronous I/O" means something else (`aio`, `io_uring`),
      so readers may be confused. I left it as it was.
- [ ] Review the proofs in `03-caching.tex`. I replaced your proof that MIN is optimal, and
      its figure, by a shorter case analysis; and your two lemmas on LRU by one. If you
      prefer the originals, they are in the git history, at commit `b1f0dbd`.
- [ ] Review the new parts of `01-dynamic-memory.tex`: the theorem on fragmentation, *How many
      free blocks are there?*, and the section *Measurements*. Check Knuth's argument (the
      "fifty-percent rule") against your copy of TAOCP; I cited it from memory.
- [ ] The garbage collection section no longer says that readers are lucky to have Richard
      Jones in Canterbury. It cites the *Garbage Collection Handbook* (2011) instead.
- [ ] Review the new parts of `09-schedulers.tex`: the theorem on utilisation, *Context
      Switches*, *What Linux Really Does*, and the affinity table. The theorem replaces your
      argument that lets D go to infinity, which showed only one direction; the original is
      at commit `e3848b9`.
- [ ] Review the new parts of `05-file-impl.tex`: *Where Is the Data?*, *What Changed Since
      Linux 4.2?*, *Memory in Front of the Disk*, and *Surviving Crashes*. Check that you are
      happy to say "some disks have lied about flushing" without a reference.
- [ ] Review the new parts of `07-net-impl.tex`: the theorems on relaxation and on rounds, the
      comparison between the two kinds of routing, and the section on TCP. I changed your
      algorithm in the figure *Distributed routing algorithm*, because it did not recover
      when a link failed (details in `revision-notes.md`).
- [ ] Review the new parts of `06-net-use.tex`: the DBLP measurement from December 2026,
      *Which one matters?*, the theorem on links, and *How fast is it?*. I wrote that the
      measurements at Kent are from around 2017, because they were already in the first
      commit, from November 2017; please correct the year if it is wrong. Say where the new one was made, if you want to.
- [ ] Review the newer parts of `02-virtual-memory.tex`: *Real page tables*, the TLB
      measurement, *Files in Memory*, and *Where Do Free Frames Come From?*.
- [ ] Look at the four figures that replaced your photos (three in `06-net-use.tex`, one in
      `07-net-impl.tex`). The photos are still in the repository, but the book does not use
      them; delete them if you like the new figures.
- [ ] `09-schedulers.tex` had a TODO asking whether the section on round robin should be
      non-optional. Nothing marks it as optional now, so I removed the TODO.
- [ ] Look at the exercises that replaced "read this man page" (all chapters except 4 and 11).
      They ask the reader to predict, try, and explain. Most man pages remain, as hints. The
      copy-on-write exercise in `02-virtual-memory.tex` was also replaced, because the
      chapter now explains the mechanism. The originals are at commit `efe392f`.

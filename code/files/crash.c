// Appends one block to a file, on a simulated disk, and tries all possible crashes.
// Between two flushes, the disk may do the writes in any order. So, if there is a crash,
// then any subset of the writes since the last flush may have been done.
#include <stdbool.h>
#include <stdio.h>

enum {
  bitmap, inode, data,          // what we want to change, from 0 to 1
  j_bitmap, j_inode, j_data,    // their copies in the journal
  commit,                       // is the journal valid?
  blocks,
  flush, end                    // not blocks
};

// A disk is a set of blocks that hold 1, represented as bits.
typedef unsigned disk;
static bool get(disk d, int block) { return d >> block & 1; }
static disk set(disk d, int block, bool v) { return (d & ~(1u << block)) | (disk) v << block; }

struct op { int block; bool value; };
#define FLUSH {flush, 0}
#define END {end, 0}

static const struct protocol { const char * name; struct op ops[16]; } protocols[] = {
  {"no care", {{bitmap, 1}, {inode, 1}, {data, 1}, FLUSH, END}},
  {"careful order", {{data, 1}, {bitmap, 1}, FLUSH, {inode, 1}, FLUSH, END}},
  {"journal", {
    {j_bitmap, 1}, {j_inode, 1}, {j_data, 1}, FLUSH, {commit, 1}, FLUSH,
    {bitmap, 1}, {inode, 1}, {data, 1}, FLUSH, {commit, 0}, FLUSH, END}},
  {"journal, first flush missing", {
    {j_bitmap, 1}, {j_inode, 1}, {j_data, 1}, {commit, 1}, FLUSH,
    {bitmap, 1}, {inode, 1}, {data, 1}, FLUSH, {commit, 0}, FLUSH, END}},
  {"journal, second flush missing", {
    {j_bitmap, 1}, {j_inode, 1}, {j_data, 1}, FLUSH, {commit, 1},
    {bitmap, 1}, {inode, 1}, {data, 1}, FLUSH, {commit, 0}, FLUSH, END}},
  {"journal, third flush missing", {
    {j_bitmap, 1}, {j_inode, 1}, {j_data, 1}, FLUSH, {commit, 1}, FLUSH,
    {bitmap, 1}, {inode, 1}, {data, 1}, {commit, 0}, FLUSH, END}},
};

typedef bool diskset[1 << blocks];

// Adds to reached all the disks that a crash during ops may leave behind.
// Returns the disk we get without a crash.
static disk crashes(disk d, const struct op * ops, diskset reached) {
  while (true) {
    int n = 0; // how many writes until the next flush
    while (ops[n].block < flush) ++n;
    disk after = d;
    for (int subset = 0; subset < 1 << n; ++subset) {
      after = d;
      for (int i = 0; i < n; ++i)
        if (subset >> i & 1) after = set(after, ops[i].block, ops[i].value);
      reached[after] = true;
    }
    d = after; // the last subset has all writes
    if (ops[n].block == end) return d;
    ops += n + 1;
  }
}

// What the file system does when it is mounted; this, too, may crash.
static disk recover(disk d, diskset reached) {
  const struct op nothing[] = {END}, replay[] = {
    {bitmap, get(d, j_bitmap)}, {inode, get(d, j_inode)}, {data, get(d, j_data)}, FLUSH,
    {commit, 0}, FLUSH, END};
  return crashes(d, get(d, commit) ? replay : nothing, reached);
}

int main() {
  printf("%-30s %7s %5s %5s %5s %7s\n", "", "crashes", "old", "new", "leak", "broken");
  for (size_t p = 0; p < sizeof(protocols) / sizeof(protocols[0]); ++p) {
    diskset reached = {false};
    crashes(0, protocols[p].ops, reached);
    for (bool more = true; more;) { // crash during recovery, crash during its recovery, ...
      more = false;
      for (disk d = 0; d < 1 << blocks; ++d) if (reached[d]) {
        diskset again = {false};
        recover(d, again);
        for (disk e = 0; e < 1 << blocks; ++e)
          if (again[e] && !reached[e]) reached[e] = more = true;
      }
    }
    int all = 0, old = 0, new = 0, leak = 0, broken = 0;
    for (disk d = 0; d < 1 << blocks; ++d) if (reached[d]) {
      diskset unused = {false};
      disk r = recover(d, unused);
      ++all;
      if (!get(r, inode)) ++*(get(r, bitmap) ? &leak : &old);
      else ++*(get(r, bitmap) && get(r, data) ? &new : &broken);
    }
    printf("%-30s %7d %5d %5d %5d %7d\n", protocols[p].name, all, old, new, leak, broken);
  }
}

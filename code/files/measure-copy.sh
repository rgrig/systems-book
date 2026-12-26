#!/bin/bash
# How does the time to copy a file depend on the size of the buffer?
# usage: measure-copy.sh [directory]     (expects ./copy to exist)
dir=$(mktemp -d "${1:-.}/copy.XXXXXX") || exit 1
trap 'rm -r "$dir"' EXIT
size=$((1 << 24)) # 16 MiB
head -c $size /dev/urandom >"$dir/source"
TIMEFORMAT=%R
for b in 1 4 16 64 256 1024 4096 16384 65536 262144 1048576; do
  # median of three runs
  t=$(for i in 1 2 3; do { time ./copy "$dir/source" "$dir/target" $b; } 2>&1; done | sort -n | sed -n 2p)
  cmp "$dir/source" "$dir/target" || exit 1
  echo "$b $t"
done

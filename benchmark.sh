#!/bin/sh
set -eu
echo method,depth,solution_moves,expanded,pruned,peak_keys,time_us,max_rss_kib
for d in 1 2 3 4; do
    for method in BFS DFS IDDFS 'IDA*' parallel; do
        "${1:-./build/rubiks_cube_solver}" --bench "$method" "$d"
    done
done

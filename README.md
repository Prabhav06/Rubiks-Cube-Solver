# Bounded Rubik’s Cube search

The original models credit Shubham Patil and Lakshya Mittal. This extension adds a Linux CLI, a bounded search implementation and reproducible comparisons. The older solver and pattern database sources remain available separately.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/rubiks_cube_solver R U F
sh benchmark.sh > results.csv
```

Use GCC with C++17 and CMake 3.20+. Quote moves containing apostrophes. The CLI replays the answer before printing it. It stops at seven moves and is intended for short scrambles.

BFS trades memory for shortest paths. DFS can return a longer solution. IDDFS deepens the bound, while IDA* uses a reverse table of 262 states within two moves of solved. Missing entries imply a lower bound of three. Search avoids consecutive turns of the same face and uses transposition pruning. Parallel search partitions initial moves across workers with private tables.

benchmark.csv contains one local run per case in a fresh process. Elapsed microseconds exclude initial table creation. Linux peak RSS includes the entire process. Small timings are noisy and parallel startup can cost more than the search. Compare expanded nodes as well as wall time. Tests replay solutions, compare optimal lengths to BFS and check move inverses across all three models.

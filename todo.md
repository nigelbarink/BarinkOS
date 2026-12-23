# TODO list

![Todo image](https://camo.githubusercontent.com/c43d969d9d071c8342e9a69cdd6acb433c541f431127738974ce22290c46f2b8/68747470733a2f2f692e696d6775722e636f6d2f4f764d5a4273392e6a7067)


This list keeps me focused and organised so I don't forget what
needs to be done. It is a expansion on the features markdown FILE which describes the features. Here I put things I need to remember 
to do on a more in depth level.

## --
[x] Setup paging  \
[ ] HELP command   
[x] Setup a proper HEAP \
[ ] Setup a proper Stack \
[x] Setup KMalloc and KFree \
[x] Merge Functioning Feature branches into sandboxKernelDev \
[ ] Remove merged feature branches \
[ ] Merge sandboxKernelDev with dev \
[x] Remove sandboxKernelDev branch \
[ ] Implement proper virtual filesystem

## Memory management (branch: heap-growth)
[ ] Task 1: Growable heap — add extendHeap(), call from malloc when no block fits,
      map new pages at heap_end via PMM + Immediate_Map. Test: malloc 100x4KiB
[ ] Task 2: Contiguous PMM allocation — allocate_blocks(count) scans bitmap for
      N consecutive free bits; free_blocks(addr, count). Test: 8 contiguous pages
[ ] Task 3: Refactor initHeap to use the growable heap (single page + on-demand growth) 


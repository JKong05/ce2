# Unit Test Images

These WTFS disk images are used for running unit tests on individual functions
completed as part of this lab. The purpose of each depends on the function
being tested.

## Inode Layer

Each disk image contains only a single file of various sizes. The specific
size of the file depends on the case being tested.

* Case 1: File is currently in small mode.
  – Case 1a: File will be in large mode, using one singly-indirect block.
  – Case 1b: Block fits in inode, still in small mode.
* Case 2: File is currently in large mode, but doesn’t use the doubly-indirect block.
  – Case 2a: File will use the doubly-indirect block.
  – Case 2b: File will use an additional singly-indirect block.
  – Case 2c: Block fits in current singly-indirect block.
* Case 3: File is current in large mode, and does use the doubly-indirect block.
  – Case 3a: File will use a new singly-indirect block added to the doubly-indirect block.
  – Case 3b: Block fits in the current singly-indirect block.


## File Layer

Each disk image contains only a single file of various sizes. For the expansion
test cases, the file is initially empty. For the shrink test cases, the file is
initially maximum-sized.


## Directory Layer

The disk contains a filesystem with many directories and files.

The root directory contains 95 files (`/file0.txt`...`/file94.txt`) and one
subdirectory (`/dir/`). Within that subdirectory are 3 files
(`/dir/file0.txt`...`/dir/file2.txt`) and 64 further subdirectories
(`/dir/subdir0`...`/dir/subdir63`) which are all empty. All files are empty.

```
/
-file0.txt
-file1.txt
...
-file94.txt
-dir/
 -subdir0/
 -subdir1/
 ...
 -subdir63/
 -file0.txt
 -file1.txt
 -file2.txt
```


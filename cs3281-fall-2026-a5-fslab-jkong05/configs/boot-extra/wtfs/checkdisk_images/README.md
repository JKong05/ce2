# CheckDisk Images

These WTFS disk images are used for testing CheckDisk. Included are "valid"
images which CheckDisk is expected to succeed on, and "corrupt" images which
CheckDisk is expected to fail.

## Valid Images

These are images that should pass CheckDisk. The goal is for enough disks to
exist to be able to pinpoint which aspect of CheckDisk is failing if it doesn't
succeed.

### checkdisk_valid1.img
An empty disk image only containing the root directory ("/").

```
/
```

### checkdisk_valid2.img
One small file ("/small.txt") using 6 blocks of data.

```
/
-small.txt
```

### checkdisk_valid3.img
One large file ("/large.txt") using 16 blocks of data and 1 indirect block.

```
/
-large.txt
```

### checkdisk_valid4.img
One huge file ("/huge.txt") using 2576 blocks of data, 11 indirect blocks, and
1 doubly-indirect block.

```
/
-huge.txt
```

### checkdisk_valid5.img
Two small files ("/small.txt" and "/other.txt") each using 6 blocks of data.

```
/
-small.txt
-other.txt
```

### checkdisk_valid6.img
Single empty directory ("/dir1/").

```
/
-dir1/
```

### checkdisk_valid7.img
Two empty directories ("/dir1/" and "/dir2/").

```
/
-dir1/
-dir2/
```

### checkdisk_valid8.img
Nested directories with a file at the bottom ("/alpha/beta/small.txt") using 6
blocks of data.

```
/
-alpha/
  -beta/
    -small.txt
```

### checkdisk_valid9.img
Various files of empty, small, and large sizes.

```
/
-hello.txt (empty)
-dir/
  -world.txt (6 data blocks)
  -filing/
    -cabinet/
      -folder/
        file.txt (16 data blocks)
```

### checkdisk_valid10.img
Added for CS 3281: a copy of `unit_test_images/directory_layer_unit_test.img`.
Its root directory holds 96 entries in three full blocks. One of them, `/dir`,
holds 67 entries (64 empty directories and 3 empty files): three blocks, the
last one partly filled. It is the only CheckDisk image with directories that
are longer than one block.

## Corrupt Images

These disks should fail when CheckDisk runs. Each is initially created with a
valid filesystem, but then has various aspects intentionally set incorrectly.
A correctly working CheckDisk utility should fail all of these.

Disk images 1 and 2 are empty file systems. All the others use a filesystem
identical to `checkdisk_valid9.img` but with corruption of some type. The
filesystem for disks 3-9 is shown below.

```
/
-hello.txt (empty)
-dir/
  -world.txt (6 data blocks)
  -filing/
    -cabinet/
      -folder/
        file.txt (16 data blocks)
```

### checkdisk_corrupt1.img
Blank disk image with some random inode bits marked as used.

### checkdisk_corrupt2.img
Blank disk image with some random data block bits marked as used.

### checkdisk_corrupt3.img
Standard files as shown above. Mark some inodes as free when they are used.

### checkdisk_corrupt4.img
Standard files as shown above. Mark some data blocks as free when they are used.

### checkdisk_corrupt5.img
Standard files as shown above. Mark an indirect block as free when it is used.

### checkdisk_corrupt6.img
Standard files as shown above. Zero out the contents of some inodes.

### checkdisk_corrupt7.img
Standard files as shown above. Zero out the contents of some directory entries.

### checkdisk_corrupt8.img
Standard files as shown above. Switch an inode in large mode to small mode.

### checkdisk_corrupt9.img
Standard files as shown above. Switch some directory mode inodes to file mode.


# SOFTENG 370 Assignment 3 — User-Space File Systems with FUSE

This project implements a **hybrid user-space file system using FUSE** as part of SOFTENG 370 — Operating Systems.

The code combines files stored in backing directories with files managed in memory, while presenting them through a single mounted file-system view.

The implementation focuses on path resolution, file metadata, reading, writing, opening, flushing, releasing, and deleting files through the FUSE interface.

---

## Project Overview

FUSE allows file-system behaviour to be implemented in user space.

Instead of writing file-system logic directly inside the kernel, file operations are handled by a user-space program.

Conceptually:

```text
User Program
    |
    | open / read / write / delete
    v
Linux Kernel
    |
    v
FUSE
    |
    v
Custom File-System Code
    |
    +----------------------+
    |                      |
    v                      v
Backing Directories   In-Memory Files
```

The file system presents these different storage locations as one mounted directory.

---

## Core Idea

The implementation combines multiple file sources into one virtual file-system view.

For example:

```text
source1/
├── alpha
└── beta

source2/
├── gamma
└── delta
```

The mounted file system can expose them together as:

```text
mount/
├── alpha
├── beta
├── gamma
└── delta
```

Files created directly through the mounted file system can also be managed separately in memory.

The user interacts only with the mounted directory, while the file-system implementation decides where each file is actually stored.

---

# Path Resolution

One of the main responsibilities of the file system is determining the real location of a requested file.

A requested mounted path such as:

```text
/alpha
```

may correspond to a file in one of the backing directories.

Conceptually:

```text
Requested Path
      |
      v
Check Source 1
      |
   Found?
   /   \
 Yes    No
 |       |
 v       v
Use    Check Source 2
File       |
         Found?
         /   \
       Yes    No
       |       |
       v       v
      Use   Check Memory
      File
```

This path-resolution logic allows files from different locations to appear inside one file system.

---

# Hybrid Storage

The implementation supports two main storage styles.

## Disk-Backed Files

Files already stored in the source directories remain backed by the real file system.

Operations on these files are forwarded to their underlying paths.

For example:

```text
mount/alpha
    |
    v
source1/alpha
```

Writing to the mounted file updates the corresponding backing file.

---

## In-Memory Files

Files created and managed directly by the custom file system can be stored in memory.

These files are available through the mounted file system without requiring a corresponding file in the backing directories.

Conceptually:

```text
Mounted File System
       |
       +--> Disk-backed file
       |
       +--> Disk-backed file
       |
       +--> Memory-only file
```

The implementation therefore needs to distinguish between files stored on disk and files stored in memory before performing each file operation.

---

# Implemented FUSE Operations

## `getattr`

`getattr` returns metadata for a requested file or directory.

The implementation determines where the requested path exists and returns the relevant file information.

Typical metadata includes:

- file type;
- file permissions;
- file size;
- timestamps.

For disk-backed files, metadata is obtained from the underlying file.

For in-memory files, the file system provides the corresponding metadata from its own stored state.

---

## `open`

`open` handles requests to open an existing file.

The implementation first determines where the file is stored.

```text
open(path)
    |
    v
Resolve File Location
    |
    +--> Backing Directory
    |
    +--> In-Memory Storage
```

Disk-backed files can use an underlying operating-system file descriptor.

In-memory files are handled by the custom file-system logic.

---

## `read`

`read` returns file content starting at a requested offset.

Conceptually:

```text
File Data
+-------------------------------+
| A | B | C | D | E | F | G | H |
+-------------------------------+
          ^
          |
        Offset
```

The implementation reads only the requested portion of the file.

For disk-backed files, data is read from the real file.

For memory-backed files, data is read from the in-memory representation.

---

## `write`

`write` stores data at a requested file offset.

For disk-backed files:

```text
mount/file
    |
    v
Underlying Source File
```

The corresponding backing file is updated.

For in-memory files, the stored memory buffer is updated instead.

The implementation must correctly handle:

- the write offset;
- the amount of data written;
- changes to file size.

---

## `flush`

`flush` handles requests to flush file data.

For files backed by a real file descriptor, the implementation ensures that the underlying file state is properly synchronized.

This operation is part of managing disk-backed files through the mounted FUSE interface.

---

## `release`

`release` is called when an opened file is closed.

The implementation uses this operation to release any file-specific resources associated with the open operation.

For disk-backed files, this can include closing the underlying file descriptor.

---

## `unlink`

`unlink` handles file deletion.

The action depends on where the file is stored.

```text
Delete Request
      |
      v
Resolve File
   /       \
Disk      Memory
 |          |
 v          v
Delete    Remove from
Backing   In-Memory
File      Storage
```

Deleting a disk-backed file removes it from the corresponding source directory.

Deleting an in-memory file removes it from the file system's internal memory structure.

---

# File-System Behaviour

The mounted directory acts as the single interface seen by the user.

For example:

```text
mount/
├── alpha
├── beta
├── gamma
├── delta
└── newfile
```

Internally, these files may be stored in different places:

```text
alpha   -> source1
beta    -> source1
gamma   -> source2
delta   -> source2
newfile -> memory
```

The file-system code hides this distinction from the user.

---

# Example Operations

## Reading a Backing File

```bash
cat mount/alpha
```

The file system resolves `alpha` to its backing location and returns its content.

---

## Writing to a Backing File

```bash
echo "hello" >> mount/alpha
```

The write is forwarded to the underlying file:

```text
source1/alpha
```

---

## Deleting a Backing File

```bash
rm mount/delta
```

The corresponding backing file is removed from its source directory.

---

## Accessing an In-Memory File

A file managed in memory can still be accessed using the same mounted path interface:

```bash
cat mount/newfile
```

The difference between disk-backed and memory-backed storage is handled internally by the file-system implementation.

---

# FUSE Request Flow

A typical operation follows this path:

```text
Application
    |
    | read("mount/alpha")
    v
Operating System
    |
    v
FUSE
    |
    v
Custom read() Implementation
    |
    v
Resolve Storage Location
    |
    +--> Read from Disk
    |
    +--> Read from Memory
    |
    v
Return Data
```

This demonstrates how FUSE allows normal file-system operations to be redirected into custom user-space code.

---

# Key Features Implemented

- FUSE-based mounted file system
- Multiple backing-directory support
- Unified virtual file-system view
- Disk-backed file access
- In-memory file handling
- Path resolution
- File metadata handling
- File opening
- File reading
- File writing
- File flushing
- File release
- File deletion
- Storage-aware operation routing

---

# Running the File System

A typical setup contains backing directories and a mount point:

```text
project/
├── source1/
├── source2/
├── mount/
└── filesystem.py
```

The exact command depends on the final file and argument names used by the implementation, but the file system is mounted by running the FUSE program with the required source directories and mount point.

Conceptually:

```bash
python3 filesystem.py source1 source2 mount
```

After mounting, the virtual file system can be inspected using normal Linux commands:

```bash
ls mount
```

```bash
cat mount/alpha
```

```bash
echo "hello" >> mount/alpha
```

```bash
rm mount/delta
```

To unmount the file system:

```bash
fusermount -u mount
```

---

# Technologies and Concepts

- Python
- FUSE
- Linux
- User-space file systems
- File-system callbacks
- File descriptors
- Path resolution
- File metadata
- Persistent storage
- In-memory storage

---

# Skills Demonstrated

This project gave me practical experience with:

- implementing a user-space file system;
- working with the FUSE interface;
- resolving virtual paths to real storage locations;
- forwarding file operations to disk-backed files;
- managing files stored in memory;
- handling file metadata;
- reading and writing using offsets;
- managing file descriptors;
- deleting files from different storage backends;
- presenting multiple storage locations through one abstraction.

---

# What I Learned

This assignment helped me understand how file systems translate normal operations such as:

```text
open
read
write
close
delete
```

into lower-level storage behaviour.

The main challenge was that files visible in the mounted directory were not necessarily stored in the same place.

The implementation therefore had to determine the origin of each file before deciding how an operation should be handled.

Working with both disk-backed and in-memory files showed how a file system can provide one consistent interface while hiding very different underlying storage mechanisms.

The project also gave me a better understanding of how FUSE connects ordinary Linux file operations to custom user-space code.

---

# Academic Notice

This repository contains work completed for **SOFTENG 370 — Operating Systems** at the University of Auckland.

It is shared for portfolio and educational purposes and should not be used to copy solutions for current or future coursework.

---

# Author

**Hargun Singh**

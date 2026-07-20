#!/usr/bin/env python3

# 
# 
# 

from __future__ import print_function, absolute_import, division

import os
import sys
import errno
import logging

from collections import defaultdict
from time import time
from stat import S_IFDIR, S_IFREG

from fuse import FUSE, FuseOSError, Operations, LoggingMixIn, fuse_get_context


class HybridFS(LoggingMixIn, Operations):
    def __init__(self, source1, source2):
        self.source1 = os.path.abspath(source1)
        self.source2 = os.path.abspath(source2)

        # Metadata for memory-only files and cached files
        self.files = {}

        # Actual file contents stored in memory
        self.data = defaultdict(bytes)

        # Tracks whether a file originally came from disk or was newly created
        # Example: self.origin["/alpha"] = "/full/path/to/source1/alpha"
        # If origin is None, the file is memory-only.
        self.origin = {}

        self.fd = 0

        now = time()
        self.files['/'] = dict(
            st_mode=(S_IFDIR | 0o755),
            st_ctime=now,
            st_mtime=now,
            st_atime=now,
            st_nlink=2
        )

        # Load initial files from both source directories into the mount listing
        self._load_source_files(self.source1)
        self._load_source_files(self.source2)

    def _load_source_files(self, source):
        """
        Adds files from a source directory into the hybrid filesystem.
        The contents are not loaded yet. Contents are loaded when open() is called.
        """
        for name in os.listdir(source):
            real_path = os.path.join(source, name)

            if os.path.isfile(real_path):
                mount_path = "/" + name

                # If duplicate file names exist, source1 gets priority because it loads first.
                if mount_path in self.files:
                    continue

                st = os.lstat(real_path)

                self.files[mount_path] = dict(
                    st_atime=st.st_atime,
                    st_ctime=st.st_ctime,
                    st_gid=st.st_gid,
                    st_mode=st.st_mode,
                    st_mtime=st.st_mtime,
                    st_nlink=st.st_nlink,
                    st_size=st.st_size,
                    st_uid=st.st_uid
                )

                self.origin[mount_path] = real_path

    def getattr(self, path, fh=None):
        """
        Returns file or directory attributes.
        Called by commands such as ls -l, cat, and many normal file operations.
        """
        if path in self.files:
            return self.files[path]

        raise FuseOSError(errno.ENOENT)

    def readdir(self, path, fh):
        """
        Lists files in the mounted directory.
        This shows files from source1, source2, and memory-only files together.
        """
        return ['.', '..'] + [name[1:] for name in self.files if name != '/']

    def open(self, path, flags):
        """
        Opens an existing file.

        For files from source1/source2:
        - read the real file from disk into memory.

        For memory-only files:
        - just open the memory version.
        """
        if path not in self.files:
            raise FuseOSError(errno.ENOENT)

        self.fd += 1

        # If the file originally came from source1/source2, cache it in memory on open.
        if path in self.origin and self.origin[path] is not None:
            real_path = self.origin[path]
            with open(real_path, 'rb') as f:
                self.data[path] = f.read()

            self.files[path]['st_size'] = len(self.data[path])

        return self.fd

    def create(self, path, mode, fi=None):
        """
        Creates a new file in mount.

        New files are memory-only and do not get written to source1 or source2.
        """
        uid, gid, pid = fuse_get_context()
        now = time()

        self.files[path] = dict(
            st_mode=(S_IFREG | mode),
            st_nlink=1,
            st_size=0,
            st_ctime=now,
            st_mtime=now,
            st_atime=now,
            st_uid=uid,
            st_gid=gid
        )

        self.data[path] = bytes()
        self.origin[path] = None

        self.fd += 1
        return self.fd

    def read(self, path, size, offset, fh):
        """
        Reads file content from memory only.
        No disk read happens here.
        """
        if path not in self.files:
            raise FuseOSError(errno.ENOENT)

        return self.data[path][offset:offset + size]

    def write(self, path, data, offset, fh):
        """
        Writes file content to memory only.
        For source files, changes are written back to disk later in release().
        """
        if path not in self.files:
            raise FuseOSError(errno.ENOENT)

        current_data = self.data[path]

        # If writing beyond current length, pad with zero bytes.
        if offset > len(current_data):
            current_data = current_data + b'\x00' * (offset - len(current_data))

        new_data = current_data[:offset] + data

        # Preserve any remaining old data after the written part
        end = offset + len(data)
        if end < len(current_data):
            new_data = new_data + current_data[end:]

        self.data[path] = new_data

        now = time()
        self.files[path]['st_size'] = len(self.data[path])
        self.files[path]['st_mtime'] = now
        self.files[path]['st_atime'] = now

        return len(data)

    def truncate(self, path, length, fh=None):
        """
        Changes file size in memory.
        This is often called when using commands like cat > file.
        """
        if path not in self.files:
            raise FuseOSError(errno.ENOENT)

        current_data = self.data[path]

        if length < len(current_data):
            self.data[path] = current_data[:length]
        else:
            self.data[path] = current_data + b'\x00' * (length - len(current_data))

        now = time()
        self.files[path]['st_size'] = length
        self.files[path]['st_mtime'] = now

        return 0

    def unlink(self, path):
        """
        Removes a file.

        If it is a real source file, remove it from the original source directory.
        If it is memory-only, remove it only from memory.
        """
        if path not in self.files:
            raise FuseOSError(errno.ENOENT)

        if path in self.origin and self.origin[path] is not None:
            os.unlink(self.origin[path])

        self.files.pop(path, None)
        self.data.pop(path, None)
        self.origin.pop(path, None)

        return 0

    def flush(self, path, fh):
        """
        Flush is called before close sometimes.
        We do not need to do disk writing here because release() handles it.
        """
        return 0

    def release(self, path, fh):
        """
        Called when the file is closed.

        If the file originally came from source1/source2, write the memory copy
        back to the original real file.

        If the file is memory-only, do not write it to disk.
        """
        if path in self.origin and self.origin[path] is not None:
            real_path = self.origin[path]

            with open(real_path, 'wb') as f:
                f.write(self.data[path])

            st = os.lstat(real_path)
            self.files[path].update(dict(
                st_atime=st.st_atime,
                st_ctime=st.st_ctime,
                st_gid=st.st_gid,
                st_mode=st.st_mode,
                st_mtime=st.st_mtime,
                st_nlink=st.st_nlink,
                st_size=st.st_size,
                st_uid=st.st_uid
            ))

        return 0


def main(source1, source2, mountpoint):
    FUSE(HybridFS(source1, source2), mountpoint, nothreads=True, foreground=True)


if __name__ == '__main__':
    if len(sys.argv) != 4:
        print('Usage: python3 fuse_hybrid.py <source1> <source2> <mount>')
        sys.exit(1)

    logging.basicConfig(level=logging.DEBUG)
    main(sys.argv[1], sys.argv[2], sys.argv[3])
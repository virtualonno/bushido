#ifndef ARCHIVE_H
#define ARCHIVE_H

/* Byte offsets from the directory itself; offsets[count] is the archive size. */
typedef struct ArchiveDirectory {
    int count;
    int offsets[0];
} ArchiveDirectory;

#endif

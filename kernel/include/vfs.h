#pragma once

#include <stddef.h>
#include <stdint.h>

#define n_arrput(x, f) \
  ({                   \
    arrput((x), (f));  \
    arrlenu((x)) - 1;  \
  })
typedef struct vfs_file      file_t;
typedef struct vfs_directory directory_t;
struct stat;

typedef struct file_ops
{
  size_t (*read)(file_t*, void*, size_t);
  size_t (*write)(file_t*, const void*, size_t);
  int (*stat)(file_t*, struct stat*);
} file_ops_t;

struct stat
{
  size_t   size;
  uint64_t mtime;
  uint16_t offset;
  uint16_t mode;
  uint16_t uid;
  uint16_t gid;
};

struct vfs_file

{
  char*        name;
  file_ops_t*  ops;
  struct stat* stat;
  void*        data;
};

struct vfs_directory
{
  char*         name;
  file_t**      files;
  directory_t** directories;
};

typedef struct filesystem
{
  const char* name; // mountpoint
  directory_t* (*mount)(void* data);
} filesystem_t;

int          mount(filesystem_t*, void*);
int          unmount(filesystem_t*);
int          open(char*, int);
int          close(int);
int          stat(int, struct stat*);
size_t       read(int, void*, size_t);
size_t       write(int, const void*, size_t);
directory_t* path_walk_dir(directory_t* cwd, char* path);
file_t*      path_walk(directory_t* cwd, char* path);
void         validate_vfs(directory_t*);

extern const filesystem_t initramfs;

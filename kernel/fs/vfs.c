// probably gonna use a mountpoint list for the VFS
// type HashMap<String, File System Driver Structure>
// File system driver structure is gonna just be pointers to read, write,
// readdir, opendir, etc

// theoretically there should be the read/write system calls which actually
// determine the mountpoint then just shove the rest to the file system driver

// TODO determine whether or not to add device details to the fs_driver
// structure

// current process
// 1. filesystem is mounted (stored in the vfs_list)
// 2. process calls open()
// 3. open() determines the mountpoint and gets an fs_driver pointer
// 4. open() calls fs->open()
// 5. fs->open() collects file information and stores it somewhere(?)
// I feel like I should use a file descriptor like system
// aka fs->open collects information about the file, stores that along with its
// own fs_driver pointer in a table of currently open files and returns an index
// into that table this way the read() function could just index into that table
// and skip having to process the mountpoint from a path at all
//
// until I can come up with a better solution I am also going to add read_bytes
// and write_bytes functions to the fs_driver for interacting with devices

#include "log.h"
#include "memory/alloc.h"
#include "stb_ds.h"
#include "stddef.h"
#include "utils.h"

#include <stdlib.h>
#include <string.h>
#include <vfs.h>

struct vfs_entry
{
  char*         key;
  filesystem_t* value;
};

static struct vfs_entry* vfs_list         = NULL;
static file_t**          descriptor_table = NULL;

static directory_t* get_root()
{
  static directory_t* root = NULL;
  if (!root) { root = kmalloc(sizeof(directory_t)); }
  return root;
}

int mount(filesystem_t* filesystem, void* data)
{
  if (shgeti(vfs_list, filesystem->name) >= 0) return -1; // mountpoint exists
  shput(vfs_list, filesystem->name, filesystem);
  directory_t* fs_root = filesystem->mount(data);
  return n_arrput(get_root()->directories, fs_root);
}

int unmount(filesystem_t* filesystem)
{
  for (int i = 0; i < arrlenu(get_root()->directories); i++)
    {
      if (strcmp(filesystem->name, get_root()->directories[i]->name) == 0)
        {
          arrdelswap(get_root()->directories, i);
          break;
        }
    }
  return shdel(vfs_list, filesystem->name);
}

void validate_vfs(directory_t* root)
{
  klog(
    "%s %zu %zu\n",
    root->name,
    arrlenu(root->files),
    arrlenu(root->directories)
  );
  for (int i = 0; i < arrlenu(root->files); i++)
    {
      file_t* file = root->files[i];
      klog("%s %p %zu\n", file->name, file->data, file->stat->size);
    }
  for (int i = 0; i < arrlenu(root->directories); i++)
    {
      klog("%s\n", root->directories[i]->name);
      validate_vfs(root->directories[i]);
    }
}

directory_t* path_walk_dir(directory_t* cwd, char* path)
{
  char* p = path;
  if (!cwd) return NULL;
  if (*p == '/') p++;
  for (; *p == '/' || *p == '\0'; p++) {}

  size_t component_len = p - path;
  char   component[100];
  memcpy(component, path, component_len);
  component[component_len] = '\0';
  for (int i = 0; i < arrlenu(cwd->directories); i++)
    {
      directory_t* dir = cwd->directories[i];
      if (strcmp(component, dir->name) == 0)
        {
          return *p == '\0' ? dir : path_walk_dir(dir, p);
        }
    }
  return NULL;
}

file_t* path_walk(directory_t* cwd, char* path)
{
  char* p = path;
  if (!cwd) return NULL;
  if (*p == '/') p++; // consume the root /
  bool is_file = false;
  bool is_dir  = false;
  for (;; p++)
    {
      if (*p == '/')
        {
          is_dir = true;
          break;
        }
      if (*p == '\0')
        {
          is_file = true;
          break;
        }
    }

  size_t component_len = p - path;
  char   component[100];
  memcpy(component, path, component_len);
  component[component_len] = '\0';
  klog("%s\n", component);
  if (is_dir)
    {
      for (int i = 0; i < arrlenu(cwd->directories); i++)
        {
          directory_t* dir = cwd->directories[i];
          if (strcmp(component, dir->name) == 0)
            {
              return path_walk(dir, p + 1);
            }
        }
    }
  if (is_file)
    {
      for (int i = 0; i < arrlenu(cwd->files); i++)
        {
          file_t* file = cwd->files[i];
          if (strcmp(component, file->name) == 0) { return file; }
        }
    }
  return NULL;
}

int open(char* path, int flags)
{
  UNUSED(flags);
  file_t* file = path_walk(get_root(), path);
  if (!file) { return -1; }
  int i;
  for (i = 0; i < arrlenu(descriptor_table); i++)
    {
      if (descriptor_table[i] == NULL) { break; }
    }
  return n_arrput(descriptor_table, file);
}

int close(int fd)
{
  if (fd < 0) { return -1; }
  descriptor_table[fd] = NULL;
  return 0;
}

size_t read(int fd, void* buf, size_t count)
{
  if (fd < 0) { return -1; }
  return descriptor_table[fd]->ops->read(descriptor_table[fd], buf, count);
}

size_t write(int fd, const void* buf, size_t count)
{

  if (fd < 0) { return -1; }
  return descriptor_table[fd]->ops->write(descriptor_table[fd], buf, count);
}

int stat(int fd, struct stat* out)
{
  if (fd < 0) { return -1; }
  if (descriptor_table[fd]->stat)
    {
      *out = *descriptor_table[fd]->stat;
      return 0;
    }
  return 1;
}

/*

*/
// Memory device (dummy)

// `buffer` needs to be at least `count` bytes long

/*
 * example
 * int open(char* path) {
 *   char* mountpoint = get_mountpoint(path);
 *   struct fs_driver* fs = load_fs(mountpoint);
 *   return fs->open(path);
 * }
 * */


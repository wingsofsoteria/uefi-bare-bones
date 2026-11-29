#include "memory/alloc.h"
#include "stb_ds.h"
#include "stddef.h"
#include "stdlib.h"
#include "utils.h"
#include "vfs.h"

#include <log.h>
#include <stdint.h>
#include <string.h>
#define BLOCK_SIZE       512
#define MAX_FILENAME_LEN 100

struct tar_header
{
  char filename[MAX_FILENAME_LEN];
  char mode[8];
  char uid[8];
  char gid[8];
  char size[12];
  char mtime[12];
  char chksum[8];
  char typeflag;
};

static directory_t* initramfs_root = NULL;

static uint64_t decimal_from_oct_string(char* octal_str, size_t count)
{
  int index = count - 2;
  int value = 0;
  int base  = 1;
  for (int i = index; i >= 0; i--)
    {
      int digit = octal_str[i] - '0';
      value    += digit * base;
      base     *= 8;

      klog(
        "digit(%c)=%d value(dec)=%d value(oct)=%o base=%d\n",
        octal_str[i],
        digit,
        value,
        value,
        base
      );
    }

  return value;
}

static uint64_t get_file_size(struct tar_header header)
{ return decimal_from_oct_string(header.size, 12); }

static size_t ram_read(file_t* file, void* buf, size_t count)
{

  void*  base         = file->data;
  size_t rem_bytes    = file->stat->size - file->stat->offset;
  size_t actual_count = rem_bytes < count ? rem_bytes : count;
  if (actual_count == 0) return -1;
  buf                 = memcpy(buf, base + file->stat->offset, actual_count);
  file->stat->offset += actual_count;
  return actual_count;
}

static size_t ram_write(file_t* file, const void* buf, size_t count)
{
  UNUSED(file);
  UNUSED(buf);
  UNUSED(count);
  return 0;
}

static int tar_stat(file_t* in)
{
  struct stat*       out    = in->stat;
  struct tar_header* header = in->data - BLOCK_SIZE;
  out->size                 = decimal_from_oct_string(header->size, 12);
  out->offset               = 0;
  out->gid                  = decimal_from_oct_string(header->gid, 8);
  out->uid                  = decimal_from_oct_string(header->uid, 8);
  out->mode                 = decimal_from_oct_string(header->mode, 8);
  out->mtime                = decimal_from_oct_string(header->mtime, 12);
  return 0;
}

static file_ops_t initramfs_ops = {
  .write = ram_write,
  .read  = ram_read,
};

static char* consume_path(char* path)
{
  char* p = path;
  for (; *p != '/' && *p != '\0'; p++) {}
  if (*p == '\0') return path;
  return consume_path(p);
}

static directory_t* tar_mount(void* data)
{
  // data is the start of the filesystem
  size_t offset = 0;
  char   bytes[BLOCK_SIZE];
  if (!initramfs_root)
    {
      initramfs_root       = kmalloc(sizeof(directory_t));
      initramfs_root->name = "initramfs";
    }
  directory_t* cwd = initramfs_root;
  for (;;)
    {
      memcpy(bytes, data + offset, BLOCK_SIZE);
      offset += BLOCK_SIZE;

      struct tar_header* header = (void*)bytes;
      if (header->filename[0] == '\0') break; // end of filesystem
      klog("%s\n", header->filename);
      uint64_t file_size = get_file_size(*header);
      switch (header->typeflag)
        {
          case '0':
          case '\0':
            {
              // parse header as file
              file_t* file = kmalloc(sizeof(file_t));
              file->data   = data + offset;
              file->name   = strdup(consume_path(header->filename));
              file->ops    = &initramfs_ops;
              file->stat   = kmalloc(sizeof(struct stat));
              tar_stat(file);
              arrput(cwd->files, file);
              break;
            }
          case '5':
            {
              // parse header as dir
              directory_t* dir = kmalloc(sizeof(directory_t));
              dir->name        = strdup(consume_path(header->filename));
              arrput(cwd->directories, dir);
              cwd = dir;
              break;
            }
          default:
            {
              abort();
            }
        }
      uint64_t blocks = (file_size / BLOCK_SIZE);
      if (file_size % BLOCK_SIZE) { blocks += 1; }
      offset += blocks * BLOCK_SIZE;
      memset(bytes, 0, BLOCK_SIZE);
    }
  validate_vfs(initramfs_root);
  return initramfs_root;
}

const filesystem_t initramfs = {
  .name  = "initramfs",
  .mount = tar_mount,
};

/*
size_t tar_read(struct vfs_info* info, void* buf, size_t requested_bytes)
{
  struct tar_info* file_info = (void*)info->file_handle;

  uint64_t start     = file_info->start + file_info->offset;
  ile_info->offset += count;
  device.sync();
  return count;
}
*/

/*
size_t tar_write(
  struct device_driver _a1,
  struct vfs_info*     _a2,
  const void*          _a3,
  size_t               _a4
)
{
  // leaving write unimplemented for tar since it would involve rebuilding the
  // archive
  return 0;
}
*/

/*
struct vfs_info tar_open(struct device_driver device, char* path, int mode)
{
  if (strlen(path) > MAX_FILENAME_LEN)
    OPEN_ERROR; // path unsupported by filesystem
  char               bytes[BLOCK_SIZE];
  uint64_t           start = 0;
  struct tar_header* header;

  return (struct vfs_info){
    .size   = get_file_size(*header),
    .offset = 0,
    ._inner = header,
  };
}

void tar_close(struct vfs_info* info)
{
  // perform filesystem specific closing tasks
}
*/

// TODO implement file operation functions

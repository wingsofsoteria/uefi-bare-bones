#include "elf.h"

#include "memory/paging.h"
#include "stdbool.h"
#include "stddef.h"
#include "stdlib.h"
#include "types.h"
#include "utils.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void* malloc(size_t);

typedef struct elf_info
{
  void* base;
  void* got;
  void* dyn_table;
  void (*entry)();
} elf_info_t;

void dl_resolver(uint64_t a, uint64_t b)
{
  printf("%llu %llu\n", a, b);
  for (;;);
}

extern void setup_dl_resolver();

bool header_check(Elf64_Ehdr* ehdr)
{
  return memcmp(ehdr->e_ident, ELFMAG, SELFMAG) == 0 &&
         ehdr->e_ident[EI_CLASS] == ELFCLASS64 &&
         (ehdr->e_type == ET_EXEC || ehdr->e_type == ET_DYN) &&
         ehdr->e_shnum <= 0;
}

void process_dyn_table(elf_info_t* info)
{
  Elf64_Dyn* dyn_table = info->dyn_table;
  for (int i = 0; dyn_table[i].d_tag != DT_NULL; i++)
    {
      Elf64_Dyn dyn = dyn_table[i];
      if (dyn.d_tag == DT_PLTGOT && !info->got)
        {
          info->got =
            (void*)((char*)dyn_table[i].d_un.d_ptr + (uint64_t)info->base);
          *(uint64_t*)(info->got + 0x08) = (uint64_t)info;
          *(uint64_t*)(info->got + 0x10) = (uint64_t)setup_dl_resolver;
        }
    }
}

void process_shdrs(elf_info_t* info)
{

  Elf64_Ehdr* ehdr = info->base;
  Elf64_Shdr* shdr = (Elf64_Shdr*)((char*)ehdr + ehdr->e_shoff);
  for (int i = 0; i < ehdr->e_shnum; i++)
    {
      if (shdr->sh_type == SHT_DYNAMIC && !info->dyn_table)
        {
          info->dyn_table = (Elf64_Dyn*)((char*)ehdr + shdr->sh_offset);
          break;
        }
      shdr = (Elf64_Shdr*)((char*)shdr + ehdr->e_shentsize);
    }
}

void process_phdrs(elf_info_t* info)
{
  Elf64_Ehdr* ehdr  = info->base;
  Elf64_Phdr* phdr  = (Elf64_Phdr*)((char*)info->base + ehdr->e_phoff);
  uint32_t    align = 4096;
  void*       addr  = NULL;
  uint64_t    begin = UINT64_MAX;
  uint64_t    end   = 0;
  uint64_t    check = 0;
  for (int i = 0; i < ehdr->e_phnum; i++)
    {
      if (phdr->p_type != PT_LOAD) { goto loop_end; };
      if (phdr->p_align > align)
        {
          printf("Align %x -> %llx\n", align, phdr->p_align);
          align = phdr->p_align;
        }
      uint64_t p_begin = phdr->p_vaddr & ~(align - 1);
      if (begin > p_begin)
        {
          printf("Begin %llx -> %llx\n", begin, p_begin);
          begin = p_begin;
        }
      uint64_t p_end = (phdr->p_vaddr + phdr->p_memsz) & ~(align - 1);
      if (end < p_end)
        {
          printf("End %llx -> %llx\n", end, p_end);
          end = p_end;
        }
      check += phdr->p_memsz;
loop_end:
      phdr = (Elf64_Phdr*)((char*)phdr + ehdr->e_phentsize);
    }

  printf("Current Stats\nAlign %x\nBegin %llx\nEnd %llx\n", align, begin, end);
  uint64_t region_size = (end - begin) / PAGE_SIZE;
  addr                 = (void*)map_contiguous_pages(
    PROGRAM_START + begin,
    begin,
    region_size + 1,
    PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER
  );
  phdr = (Elf64_Phdr*)((char*)info->base + ehdr->e_phoff);
  for (int i = 0; i < ehdr->e_phnum; i++)
    {
      if (phdr->p_type != PT_LOAD) { goto loop_end_2; }
      printf(
        "Phdr:\nType %d\nFlags %d\nOffset %llx\nVaddr %llx\nPaddr %llx\nFilesz "
        "%llx\nMemsz %llx\nAlign %llx\n",
        phdr->p_type,
        phdr->p_flags,
        phdr->p_offset,
        phdr->p_vaddr,
        phdr->p_paddr,
        phdr->p_filesz,
        phdr->p_memsz,
        phdr->p_align
      );
      memset((char*)addr + phdr->p_vaddr - begin, 0, phdr->p_memsz);
      memcpy(
        (char*)addr + phdr->p_vaddr - begin,
        (char*)ehdr + phdr->p_offset,
        phdr->p_filesz
      );
loop_end_2:
      phdr = (Elf64_Phdr*)((char*)phdr + ehdr->e_phentsize);
    }
  void* entry = addr + ehdr->e_entry - begin;
  printf("program mem: %p %p\n", addr, addr + (region_size * PAGE_SIZE));
  printf("entry %p\n", entry);
  info->entry = entry;
}

void debug_elf_file(void* ptr)
{
  Elf64_Ehdr* ehdr = ptr;
  elf_info_t* info = malloc(sizeof(elf_info_t));
  // if (!header_check(ehdr)) { return; }
  printf("Pass %p\n", ehdr);
  memset(info, 0, sizeof(elf_info_t));
  info->base = ehdr;
  process_shdrs(info);
  process_phdrs(info);
  jump_usermode(info->entry);
}


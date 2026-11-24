#include "elf.h"

#include "stddef.h"

#include <stdio.h>
#include <string.h>

void debug_elf_file(void* ptr)
{
  Elf64_Ehdr* ehdr = ptr;
  if (
    memcmp(ehdr->e_ident, ELFMAG, SELFMAG) != 0 ||
    ehdr->e_ident[EI_CLASS] != ELFCLASS64 || ehdr->e_type != ET_EXEC ||
    ehdr->e_shnum <= 0
  )
    {
      return;
    }
  printf("Pass %p\n", ehdr);
  Elf64_Shdr* shdr          = (Elf64_Shdr*)((char*)ehdr + ehdr->e_shoff);
  Elf64_Dyn*  dyn_table     = NULL;
  int         d_entry_count = -1;
  for (int i = 0; i < ehdr->e_shnum; i++)
    {
      printf("%d %p %td\n", shdr->sh_type, shdr, (void*)shdr - ptr);
      if (shdr->sh_type == SHT_DYNAMIC)
        {
          dyn_table     = (Elf64_Dyn*)((char*)ehdr + shdr->sh_offset);
          d_entry_count = shdr->sh_size / sizeof(Elf64_Dyn);
          break;
        }
      shdr = (Elf64_Shdr*)((char*)shdr + ehdr->e_shentsize);
    }
  printf("Found %d dynamic entries\n", d_entry_count);
}

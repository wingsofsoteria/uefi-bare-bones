#pragma once
#include <stdbool.h>
#include <stdint.h>
/*#ifdef KERNEL_USE_LIMINE
  #define KERNEL_START 0xffffffff80000000
#else
  #define KERNEL_START
#endif
*/
#define ALIGN_UP(x, a)     (((x) + (a) - 1) & ~((a) - 1))
#define ALIGN_DOWN(x, a)   ((x) & ~(a - 1))
#define PAGE_ALIGN(x)      ((x) & ~4095)
#define IS_ALIGNED(x, a)   (((x) & ((a) - 1)) == 0)
#define IS_PAGE_ALIGNED(x) IS_ALIGNED(x, PAGE_SIZE)
#define PROGRAM_START      0xFFFF8A0000000000
extern uint64_t hhdm_mapping;
extern int      _kernel_end_addr;
extern int      _kernel_start_addr;
extern uint64_t heap_start;
extern uint64_t heap_size;

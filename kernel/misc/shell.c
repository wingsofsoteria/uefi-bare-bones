#include "shell.h"

#include "config.h"
#include "keyboard.h"
#include "log.h"
#include "memory/alloc.h"
#include "stdlib.h"
#include "terminal/tty.h"
#include "utils.h"
#include "vfs.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static char* shell_cmd;
static int   shell_size;
static int   shell_cur;
static int   enabled = 0;
static int   args    = 0;

/*static const char* command_list[COMMAND_COUNT] = {"test", "exit", "rem",
                                                  "jump"};

static void                test(void* _unused);
static void                exit(void* _unused);
static void                rem(void* comment);
static void                jump(void* function);
static const task_function commands[COMMAND_COUNT] = {test, exit, rem, jump};
*/
void checkpoint(char* name)
{
  klog("CHECKPOINT %s [yN]", name);

  while (1)
    {
      if (is_key_pressed('y'))
        {
          tty_delc();
          putchar('\n');
          break;
        }
    }
}

extern uint64_t resolve_function_address(char*);

static void call_function(void (*rip)(void)) { rip(); }

static void call_command(void (*rip)(int, char**), int argc, char** argv)
{ rip(argc, argv); }
// NOLINTNEXTLINE(misc-use-internal-linkage)
void kexit() { kernel_config.kexit = 1; }

static void jump(void* function)
{
  uint64_t rip = resolve_function_address((char*)(function + 1));
  klog("RIP: %llx %s\n", rip, (char*)function);
  if (rip == 0)
    {
      printf("Could not locate function %s\n", (char*)function);
      return;
    }
  call_function((void*)rip);
}

void cat(int argc, char** argv)
{
  if (argc < 3)
    {
      printf("Usage: cat <format> <filename>\nFormat is one of hex,txt,bin\n");
      return;
    }
  char* format   = argv[1];
  char* filename = argv[2];
  int   fd       = open(filename, 0);
  if (fd < 0)
    {
      printf("Error: File not Found\n");
      return;
    }
  struct stat st;
  stat(fd, &st);
  char*  buffer     = kmalloc(st.size);
  size_t count      = read(fd, buffer, st.size);
  char*  format_str = "";

  if (!strcmp(format, "hex")) { format_str = "%.2X "; }
  else if (!strcmp(format, "bin")) { format_str = "%b "; }
  else if (!strcmp(format, "txt")) { format_str = "%c"; }
  else
    {
      printf("Error: unknown format \'%s\'\n", format);
      close(fd);
      return;
    }
  for (int i = 0; i < count; i++) { printf(format_str, buffer[i] & 0xFF); }
  putchar('\n');
  kfree(buffer);
  close(fd);
}

void rem(int argc, char** argv)
{
  for (int i = 0; i < argc; i++) { klog("\'%s\'\n", argv[i]); }
}

// NOLINTNEXTLINE(misc-use-internal-linkage)
void test() { printf("test command! :3\n"); }

void push_char(char ch)
{
  if (shell_cur >= shell_size)
    {
      shell_size += 80;
      shell_cmd   = krealloc(shell_cmd, shell_size);
    }
  if (ch == '\n')
    {
      shell_cmd[shell_cur] = 0;
      execute_command();
      return;
    }
  shell_cmd[shell_cur++] = ch;
  putchar(ch);
}

void del_char()
{
  shell_cmd[--shell_cur] = 0;
  tty_delc();
}

void init_shell()
{
  enabled    = 1;
  shell_cur  = 0;
  shell_size = 80;
  shell_cmd  = kmalloc(shell_size * sizeof(char));
  putchar('>');
}

extern void dump_function_names();

static int is_digit16(char c)
{
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') ||
         (c >= 'a' && c <= 'f');
}

static uint64_t naive_atoi16(char* str, int len)
{
  char*    p     = str;
  uint64_t value = 0;
  for (int i = 0; i < len && *p; i++)
    {
      if (!is_digit16(*p)) { break; }
      if (*p <= '9') { value = (value * 16) + (*p - '0'); }
      if (*p >= 'A')
        {
          value = (value * 16) + ((*p - 'A') & (~('a' ^ 'A'))) + 10;
        }
      p++;
    }

  return value;
}

int shell_prompt_hex(char* msg)
{
  puts(msg);
  char input[4];
  int  len = 0;
  for (int i = 0; i < 4; i++)
    {
      char ch = getch();
      if (ch == '\n')
        {
          len = i + 1;
          break;
        }
      input[i] = ch;
    }

  uint64_t value = naive_atoi16(input, 4);
  return value;
}

void execute_command()
{
  if (!enabled)
    {
      shell_cur = 0;
      shell_cmd = memset(shell_cmd, 0, shell_size);
      return;
    }
  putchar('\n');
  if (shell_cur == 0) { goto fini; }
  char  cmd[100];
  char* args[100];
  int   cmd_len = 0;

  for (; shell_cmd[cmd_len] != 0 && shell_cmd[cmd_len] != ' '; cmd_len++) {}
  memcpy(cmd, shell_cmd, cmd_len);
  cmd[cmd_len] = 0;
  args[0]      = cmd;

  uint64_t rip = resolve_function_address(cmd);
  if (shell_cmd[cmd_len] == 0) { goto execute; }

  int arg_start = cmd_len + 1;
  int arg_len   = 1;
  klog("\'%s\'\n", shell_cmd + arg_start);
  while (true)
    {
      char* ptr = strchr(shell_cmd + arg_start, ' ');
      if (ptr == NULL)
        {
          args[arg_len++] = strdup(shell_cmd + arg_start);
          if (!args[arg_len]) { abort(); }
          break;
        }
      int   len = ptr - (shell_cmd + arg_start);
      char* str = kmalloc(len);
      memcpy(str, shell_cmd + arg_start, len);
      str[len]        = '\0';
      args[arg_len++] = str;
      arg_start      += len + 1;
    }
  /*int      index = 0;
  for (; index < COMMAND_COUNT; index++) {
    int count = strlen(command_list[index]);
    if (strncmp(shell_cmd, command_list[index], count) == 0) {
      char* args = NULL;
      if (count < shell_cur) {
        args = (void*)(shell_cmd + count);
      }
      commands[index](args);
      goto fini;
    }
  }*/
execute:
  if (rip != 0)
    {
      if (arg_len == 0) { call_function((void*)rip); }
      else
        {
          call_command((void*)rip, arg_len, args);
          for (int i = 1; i < arg_len; i++)
            {
              kfree(args[i]);
              args[i] = NULL;
            }
        }
    }
  else
    {
      dump_function_names();
    }
fini:
  shell_cur = 0;
  shell_cmd = memset(shell_cmd, 0, shell_size);
  putchar('>');
}

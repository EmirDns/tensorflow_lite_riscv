// syscalls_shim.cc
extern "C" {
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

// Provided by your linker script
extern unsigned char __heap_start[];
extern unsigned char __heap_end[];
static unsigned char* heap = __heap_start;

// Minimal heap for malloc/new
caddr_t _sbrk(int incr) {
  unsigned char* prev = heap;
  if (heap + incr > __heap_end) { errno = ENOMEM; return (caddr_t)-1; }
  heap += incr;
  return (caddr_t)prev;
}

// No I/O: just fail cleanly (removes nosys warnings)
int _write(int, const void*, size_t) { errno = ENOSYS; return -1; }
int _read (int, void*, size_t)       { errno = ENOSYS; return -1; }
int _close(int)                      { errno = ENOSYS; return -1; }
off_t _lseek(int, off_t, int)        { errno = ENOSYS; return -1; }
int _isatty(int)                     { return 0; }            // not a TTY
int _fstat(int, struct stat* st)     { if (st) st->st_mode = S_IFCHR; return 0; }
int _kill(pid_t, int)                { errno = ENOSYS; return -1; }
pid_t _getpid(void)                  { return 1; }

// Optional: if something calls exit(), just spin
void _exit(int) { for(;;) {} }
} // extern "C"


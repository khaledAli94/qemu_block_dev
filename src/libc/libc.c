
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/times.h>
#include <sys/time.h>
#include <sys/unistd.h>

#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <signal.h>
#include <time.h>

#include <uart.h>

/* Linker symbols */
extern char __heap_start;
extern char __heap_end;

/* Heap management */
static char *heap_current = &__heap_start;

/* ----------------------------------------
 * MEMORY MANAGEMENT
 * ---------------------------------------- */

void *_sbrk(ptrdiff_t incr)
{
    char *previous = heap_current;

    if (incr < 0 ||
        incr > (ptrdiff_t)(&__heap_end - heap_current))
    {
        errno = ENOMEM;
        return (void *)-1;
    }

    heap_current += incr;

    return previous;
}

/* ----------------------------------------
 * UART / STANDARD INPUT AND OUTPUT
 * ---------------------------------------- */

int _write(int fd, const char *ptr, int len)
{
    if (fd != STDOUT_FILENO && fd != STDERR_FILENO)
    {
        errno = EBADF;
        return -1;
    }

    int written = 0;

    while (written < len)
    {
        if (ptr[written] == '\n')
            sys_uart_putc('\r');

        sys_uart_putc(ptr[written]);
        written++;
    }

    return written;
}

int _read(int fd, char *ptr, int len)
{
    if (fd != STDIN_FILENO)
    {
        errno = EBADF;
        return -1;
    }

    int received = 0;

    while (received < len)
    {
        char c = sys_uart_getc();

        ptr[received++] = c;

        if (c == '\n' || c == '\r')
            break;
    }

    return received;
}

/* ----------------------------------------
 * FILE DESCRIPTORS
 * ---------------------------------------- */

int _isatty(int fd)
{
    return (fd >= STDIN_FILENO && fd <= STDERR_FILENO);
}

int _close(int fd)
{
    (void)fd;
    errno = EBADF;
    return -1;
}

int _fstat(int fd, struct stat *st)
{
    if (fd < STDIN_FILENO || fd > STDERR_FILENO)
    {
        errno = EBADF;
        return -1;
    }

    st->st_mode = S_IFCHR;
    return 0;
}

int _lseek(int fd, int offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;

    errno = ESPIPE;
    return -1;
}

/* ----------------------------------------
 * PROCESS MANAGEMENT STUBS
 * ---------------------------------------- */

int _getpid(void)
{
    return 1;
}

int _kill(int pid, int sig)
{
    (void)pid;
    (void)sig;

    errno = EINVAL;
    return -1;
}

/* ----------------------------------------
 * TIME SUPPORT
 * ---------------------------------------- */

clock_t _times(struct tms *buf)
{
    (void)buf;

    return (clock_t)-1;
}

int _gettimeofday(struct timeval *tv,
                  void *tz)
{
    (void)tv;
    (void)tz;

    errno = ENOSYS;
    return -1;
}

/* ----------------------------------------
 * PROGRAM TERMINATION
 * ---------------------------------------- */

void _exit(int status)
{
    (void)status;

    __asm__ volatile ("cpsid if");

    while (1)
        ;
}

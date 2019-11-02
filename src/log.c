#include "config.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include "lib.h"
#include "log.h"
#include "hw.h"
#include "os.h"
#include "util.h"

/* ------------------------------------------------------------------------- */

#define MAX_MSG_LEN (1024 * 2)

static char msgbuf[MAX_MSG_LEN] = "";
bool log_direct_enabled = true;

static FILE *log_fd = NULL;

/* ------------------------------------------------------------------------- */

static int log_file_open(const char *filename)
{
    if (filename && (filename[0] != '\0')) {
        log_fd = fopen(filename, "w");
        if (!log_fd) {
            return -1;
        }
    }
    return 0;
}

static void log_file_close(void)
{
    if (log_fd) {
        fclose(log_fd);
        log_fd = NULL;
    }
}

static void log_file_write(const char *msg)
{
    if (log_fd) {
        if (fputs(msg, log_fd) < 0) {
            log_file_close();
            log_error("Log: writing failed!\n");
        } else if (fflush(log_fd) != 0) {
            log_file_close();
            log_error("Log: flush failed!\n");
        }
    }
}

/* ------------------------------------------------------------------------- */

int log_file_init(void)
{
    const char *filename = NULL;
    char *filenamea = NULL;
    int ret = 0;
    if (opt_logfile_path) {
        filename = opt_logfile_path;
    } else {
        char namebuf[128];
        if (os_get_fname_log(namebuf, 128)) {
            const char *path = os_get_path_user();
            filename = filenamea = util_concat(path, FSDEV_DIR_SEP_STR, namebuf, NULL);
        }
    }
    if (filename) {
        if ((os_make_path_for(filename) != 0) || (log_file_open(filename) != 0)) {
            log_error("Log: opening %s failed!\n", filename);
            ret = -1;
        }
        if (filenamea) {
            lib_free(filenamea);
            filenamea = NULL;
        }
        filename = NULL;
    }
    return ret;
}

void log_file_shutdown(void)
{
    log_file_close();
}

void log_message_direct(const char *msg)
{
    if (log_fd) {
        log_file_write(msg);
    }
    if (log_direct_enabled) {
        fputs(msg, stdout);
    }
}

void log_warning_direct(const char *msg)
{
    if (log_fd) {
        log_file_write(msg);
    }
    if (log_direct_enabled) {
        fputs(msg, stderr);
    }
}

void log_error_direct(const char *msg)
{
    if (log_fd) {
        log_file_write(msg);
    }
    if (log_direct_enabled) {
        fputs(msg, stderr);
    }
}

void log_message(const char* format, ...)
{
    va_list ap;

    va_start(ap, format);
    vsnprintf(msgbuf, MAX_MSG_LEN, format, ap);
    va_end(ap);

    log_message_direct(msgbuf);
}

void log_warning(const char *format, ...)
{
    va_list ap;
    int len;

    len = snprintf(msgbuf, MAX_MSG_LEN, "warning: ");

    va_start(ap, format);
    vsnprintf(&msgbuf[len], MAX_MSG_LEN - len, format, ap);
    va_end(ap);

    log_warning_direct(msgbuf);
}

void log_error(const char *format, ...)
{
    va_list ap;
    int len;

    len = snprintf(msgbuf, MAX_MSG_LEN, "error: ");

    va_start(ap, format);
    vsnprintf(&msgbuf[len], MAX_MSG_LEN - len, format, ap);
    va_end(ap);

    log_error_direct(msgbuf);
}

void log_fatal_and_die(const char *format, ...)
{
    va_list ap;
    int len;

    len = snprintf(msgbuf, MAX_MSG_LEN, "FATAL: ");

    va_start(ap, format);
    vsnprintf(&msgbuf[len], MAX_MSG_LEN - len, format, ap);
    va_end(ap);

    log_error_direct(msgbuf);
    raise(SIGINT);
    exit(EXIT_FAILURE);
}

#ifndef IDACME_LOG_H
#define IDACME_LOG_H

#include "types.h"

extern bool log_direct_enabled;

extern int log_file_init(void);
extern void log_file_shutdown(void);

extern void log_message_direct(const char *msg);
extern void log_warning_direct(const char *msg);
extern void log_error_direct(const char *msg);

extern void log_message(const char *format, ...);
extern void log_warning(const char *format, ...);
extern void log_error(const char *format, ...);
extern void log_fatal_and_die(const char *format, ...);

#define LOG_DEBUG(x)
#define IF_DEBUG(x)

#endif

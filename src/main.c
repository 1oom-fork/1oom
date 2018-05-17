#include "config.h"

#include <stdio.h>
#include <stdlib.h>

#include "main.h"
#include "hw.h"
#include "lbx.h"
#include "log.h"
#include "os.h"
#include "ui.h"

#ifdef __MORPHOS__
unsigned long __stack = 1024000;
static const char *version __attribute__((used)) = "$VER: " PACKAGE_NAME " " PACKAGE_VERSION " (" __AMIGADATE__ ")";
#endif

/* -------------------------------------------------------------------------- */

static int main_init(void)
{
    if (0
      || hw_init()
      || ui_init()
    ) {
        return 1;
    }
    return 0;
}

static void main_shutdown(void)
{
    main_do_shutdown();
    lbxfile_shutdown();
    ui_shutdown();
    hw_shutdown();
    os_shutdown();
    log_message("Thanks for playing Master of Orion.\n");
    log_file_shutdown();
}

/* -------------------------------------------------------------------------- */

int main_1oom(int argc, char **argv)
{
    if (hw_early_init()) {
        return 1;
    }
    if (lbxfile_init()) {
        return 1;
    }
    if (options_parse_early(argc, argv)) {
        return 1;
    }
    log_file_init();
    log_message("1oom: main:%s ui:%s hw:%s os:%s\n", idstr_main, idstr_ui, idstr_hw, idstr_os);
    atexit(main_shutdown);
    if (main_init()) {
        return 2;
    }
    if (options_parse(argc, argv)) {
        return 3;
    }
    if (lbxfile_find_dir()) {
        return 4;
    }
    log_message("USER: '%s'\n", os_get_path_user());
    return main_do();
}

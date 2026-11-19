AC_INIT([1oom], [0.1])

AC_ARG_ENABLE(static, AS_HELP_STRING([--enable-static], [enable static builds]))
AC_ARG_ENABLE(fault-finding, AS_HELP_STRING([--enable-fault-finding], [add more warnings]))
AC_ARG_WITH(samplerate, AS_HELP_STRING([--without-samplerate], [do not try to use libsamplerate]))
AC_ARG_ENABLE(tools, AS_HELP_STRING([--disable-tools], [disables extra tools]))
AC_ARG_ENABLE(uiclassic, AS_HELP_STRING([--disable-uiclassic], [disables classic UI]))
AC_ARG_ENABLE(hwsdl1, AS_HELP_STRING([--disable-hwsdl1], [disables SDL1 HW]))
AC_ARG_ENABLE(hwsdl2, AS_HELP_STRING([--disable-hwsdl2], [disables SDL2 HW]))
AC_ARG_ENABLE(hwsdl3, AS_HELP_STRING([--disable-hwsdl3], [disables SDL3 HW]))
AC_ARG_ENABLE(hwalleg4, AS_HELP_STRING([--disable-hwalleg4], [disables Allegro 4 HW]))
AC_ARG_ENABLE(hwx11, AS_HELP_STRING([--disable-hwx11], [disables Xorg HW]))
AC_ARG_ENABLE(hwwin32, AS_HELP_STRING([--disable-hwwin32], [disables Win32 HW]))

AC_CONFIG_SRCDIR([src/main.c])
AC_CONFIG_AUX_DIR([build-aux])
AM_INIT_AUTOMAKE([-Wall foreign])
AM_SILENT_RULES

AC_CANONICAL_HOST

user_cflags=$CFLAGS

m4_version_prereq([2.70],
  [AC_PROG_CC],
  [AC_PROG_CC_C99]
)
AC_PROG_CPP
m4_ifdef([AM_PROG_AR], [AM_PROG_AR])
AC_CHECK_TOOL(RANLIB, ranlib, :)
AC_CHECK_TOOL(STRIP, strip, :)
AC_PROG_INSTALL

AC_C_BIGENDIAN

if test -z "$user_cflags" ; then

    dnl Check for the type of compiler first.
    if test x"$GCC" = "xyes" ; then
        warnings_c="-Wall -Wextra -std=c99 -pedantic -Wstrict-prototypes -Wsign-conversion -Wcast-align=strict"
        extra_warnings_c="-Wconversion -Wshadow=local -fno-omit-frame-pointer -fsanitize=address -fsanitize=undefined -static-libasan"
        if test x"$enable_fault_finding" = "xyes" ; then
            warnings_c="$warnings_c $extra_warnings_c"
        else
            warnings_c="$warnings_c -Wno-unused-parameter"
        fi

        dnl Set appropriate optimization options (better than the default -g -O)
        dnl if using GCC.
        dnl If the user has specified her own `CFLAGS', we do not override them.
	if test x"$enable_fault_finding" = "xyes" ; then
            optimization_c="-O1"
	else
            optimization_c="-O3"
	fi

        dnl Use -g if available.
        if test x"$ac_cv_prog_cc_g" = "xyes" ; then
            CFLAGS="-g $optimization_c $warnings_c"
        else
            CFLAGS="$optimization_c $warnings_c"
        fi
    fi

    dnl (If not on GCC, just keep the defaults, which are very conservative).
fi


dnl - check common stuff

AC_CHECK_HEADERS(inttypes.h stdbool.h sys/stat.h sys/time.h)
AC_CHECK_FUNCS(atexit gettimeofday stat strcasecmp)


dnl - OS detection

dnl - check for win32 headers

AC_CHECK_HEADERS([wtypes.h winnt.h], [is_win32=yes; AC_DEFINE(IS_WINDOWS,, [Compiling for Windows])], [is_win32=no],
[[#ifdef HAVE_WTYPES_H
#include <wtypes.h>
#endif
#ifdef HAVE_WINNT_H
#include <winnt.h>
#endif
]])

dnl - check for msdos

if test x"$host_vendor" = "xgo32" -o x"$host_vendor" = "xmsdos" -o x"$host_os" = "xmsdosdjgpp"; then
    AC_DEFINE(IS_MSDOS,, [Compiling for MSDOS])
fi

if test x"$is_win32" != "xyes"; then
    if test x"$ac_cv_func_stat" != "xyes" -o x"$ac_cv_header_sys_stat_h" != "xyes"; then
        AC_MSG_ERROR([Unsupported build system!])
    fi
    if test x"$ac_cv_func_gettimeofday" != "xyes" -o x"$ac_cv_header_sys_time_h" != "xyes"; then
        AC_MSG_ERROR([Unsupported build system!])
    fi
fi

dnl - check for android

if test x"${host_os#linux-android}" != x"$host_os"; then
    AC_DEFINE(IS_ANDROID,, [Compiling for Android])
    AM_CONDITIONAL(BUILD_AS_LIB, true)
    build_as_lib=yes
    CFLAGS="$CFLAGS -fPIC"
else
    AM_CONDITIONAL(BUILD_AS_LIB, false)
    build_as_lib=no
fi


dnl - optional features

if test x"$enable_static" = "xyes"; then
    LDFLAGS="$LDFLAGS -static"
fi

dnl - check for pkg-config
dnl The failing result is "false" for $pkg_config --exists foo to fail.
AC_CHECK_TOOLS(pkg_config, pkg-config, false)

dnl - libsamplerate

SAMPLERATE_LIBS=
AS_IF([test x"$with_samplerate" != "xno"], [
    AC_CHECK_LIB(samplerate, src_new, [have_samplerate=yes; SAMPLERATE_LIBS="-lsamplerate"], [
        AS_IF([test "x$with_samplerate" = "xyes"], [AC_MSG_FAILURE(
            [--with-samplerate was given, but test for libsamplerate failed])
        ])
    ])
])
AC_SUBST(SAMPLERATE_LIBS)

if test x"$have_samplerate" = "xyes"; then
    AC_DEFINE(HAVE_SAMPLERATE,,[Enable libsamplerate])
fi


dnl - SDL1
dnl Check and setup SDL 1.2 compilation.

AM_CONDITIONAL(COMPILE_HW_SDL1, false)
HW_SDL1_CFLAGS=
HW_SDL1_LIBS=
if test x"$enable_hwsdl1" != "xno"; then
    dnl check for sdl-config
    AC_CHECK_TOOLS(sdl_config, sdl-config, no)

    old_cflags=$CFLAGS
    old_LIBS="$LIBS"
    old_sdl_libs=$HW_SDL1_LIBS

    dnl First check for user supplied libs/cflags.
    dnl In none are given, try sdl-config.
    dnl If no sdl-config was found, try pkg-config.
    dnl If this fails, we assume that there are no extra CFLAGS
    dnl and that libSDL can be found in the default lib search path.
    if test x"$SDL1_LIBS" != "x" -o x"$SDL1_CFLAGS" != "x"; then
        HW_SDL1_CFLAGS="$CFLAGS $SDL1_CFLAGS"
        HW_SDL1_LIBS="$SDL1_LIBS"
    elif test x"$sdl_config" != "xno"; then
        HW_SDL1_CFLAGS="$CFLAGS `$sdl_config --cflags`"
        if test x"$enable_static" = "xyes"; then
            HW_SDL1_LIBS="`$sdl_config --static-libs`"
        else
            HW_SDL1_LIBS="`$sdl_config --libs`"
        fi
    elif $pkg_config --exists sdl; then
        HW_SDL1_CFLAGS="$CFLAGS `$pkg_config --cflags sdl`"
        if test x"$enable_static" = "xyes"; then
            HW_SDL1_LIBS="`$pkg_config --static --libs sdl`"
        else
            HW_SDL1_LIBS="`$pkg_config --libs sdl`"
        fi
    else
        HW_SDL1_LIBS="-lSDL"
    fi

    CFLAGS="$HW_SDL1_CFLAGS"
    LIBS="$HW_SDL1_LIBS"

    dnl check for the SDL/SDL.h header
    AC_CHECK_HEADERS(SDL/SDL.h,[AC_CHECK_LIB(SDL, SDL_SetVideoMode,
                     [],
                     [CFLAGS=$old_cflags; break],$EXTRA_SDL1_LIBS)],
                     [CFLAGS=$old_cflags; break])
    LIBS="$old_LIBS"

    if test x"$ac_cv_lib_SDL_SDL_SetVideoMode" != "xyes"; then
        AC_MSG_WARN([SDL1 headers and/or libraries missing!])
    else
        AC_DEFINE(USE_HWSDL1,,[Enable SDL1 HW support.])
        AM_CONDITIONAL(COMPILE_HW_SDL1, true)
        have_sdl1=yes

        dnl check for SDL_mixer
        AC_MSG_CHECKING(for the SDL_mixer library)

        old_sdl_libs="$HW_SDL1_LIBS"
        if test x"$SDL1MIXER_LIBS" != "x"; then
            HW_SDL1_LIBS="$HW_SDL1_LIBS $SDL1MIXER_LIBS"
        elif $pkg_config --exists SDL_mixer; then
            if test x"$enable_static" = "xyes"; then
                HW_SDL1_LIBS="`$pkg_config --static --libs SDL_mixer`"
            else
                HW_SDL1_LIBS="`$pkg_config --libs SDL_mixer`"
            fi
        else
            HW_SDL1_LIBS="$HW_SDL1_LIBS -lSDL_mixer"
        fi
        LIBS="$old_LIBS $HW_SDL1_LIBS"
        AC_LINK_IFELSE(
            [AC_LANG_PROGRAM([#include "SDL/SDL_mixer.h"], [Mix_LoadMUS(0)])],
            [AC_MSG_RESULT(yes); have_sdl1mixer=yes],
            [AC_MSG_RESULT(no); HW_SDL1_LIBS="$old_sdl_libs"])
        LIBS="$old_LIBS"

        if test x"$have_sdl1mixer" = "xyes"; then
            AC_DEFINE(HAVE_SDL1MIXER,,[Enable SDL_mixer])
        else
            AC_MSG_WARN([SDL_mixer not found, audio disabled!])
        fi

        dnl check for OpenGL libs
        AC_MSG_CHECKING(for the OpenGL library)

        old_sdl_libs="$HW_SDL1_LIBS"
        HW_SDL1_LIBS="$HW_SDL1_LIBS -lGL"
        LIBS="$old_LIBS $HW_SDL1_LIBS"
        AC_LINK_IFELSE(
            [AC_LANG_PROGRAM([#include <SDL/SDL_opengl.h>], [glViewport(1,2,3,4)])],
            [AC_MSG_RESULT(yes); have_sdl1gl_lib=yes],
            [AC_MSG_RESULT(no); HW_SDL1_LIBS="$old_sdl_libs"])
        LIBS="$old_LIBS"

        if test x"$have_sdl1gl_lib" != "xyes"; then
            AC_MSG_CHECKING(whether we can use the opengl32 library)
            old_sdl_libs="$HW_SDL1_LIBS"
            HW_SDL1_LIBS="$HW_SDL1_LIBS -lopengl32"
            LIBS="$LIBS $HW_SDL1_LIBS"
            AC_LINK_IFELSE(
                [AC_LANG_PROGRAM([#include "SDL/SDL_opengl.h"], [glViewport(1,2,3,4)])],
                [AC_MSG_RESULT(yes); have_sdl1gl_lib=yes],
                [AC_MSG_RESULT(no); HW_SDL1_LIBS="$old_sdl_libs"])
            LIBS="$old_LIBS"
        fi

        if test x"$have_sdl1gl_lib" = "xyes"; then
            AC_DEFINE(HAVE_SDL1GL,,[Enable SDL1 OpenGL])
        else
            AC_MSG_WARN([SDL1 OpenGL not available, graphics resizing disabled!])
        fi

        AC_MSG_CHECKING(for the SDLmain library)
        old_sdl_libs="$HW_SDL1_LIBS"
        HW_SDL1_LIBS="$HW_SDL1_LIBS -lSDLmain -lSDL"
        LIBS="$LIBS $HW_SDL1_LIBS"
        AC_LINK_IFELSE(
            [AC_LANG_PROGRAM([#include "SDL/SDL_main.h"
                     int main(int argc, char *argv[])
                     { return 0; }
                     #undef main
                     #define main something_else],
                     [return 0;])],
            [AC_MSG_RESULT(yes); have_sdlmain=yes],
            [AC_MSG_RESULT(no); HW_SDL1_LIBS="$old_sdl_libs"])
        LIBS="$old_LIBS"

        if test x"$have_sdlmain" != "xyes"; then
            AC_MSG_CHECKING(whether we can use the SDLmain library when adding -lmingw32)
            old_sdl_libs="$HW_SDL1_LIBS"
            HW_SDL1_LIBS="$HW_SDL1_LIBS -lmingw32 -lSDLmain -lSDL"
            LIBS="$LIBS $HW_SDL1_LIBS"
            AC_LINK_IFELSE(
                [AC_LANG_PROGRAM([#include "SDL/SDL_main.h"
                         int main(int argc, char *argv[])
                         { return 0; }
                         #undef main
                         #define main something_else],
                         [return 0;])],
                [AC_MSG_RESULT(yes); have_sdlmain=yes],
                [AC_MSG_RESULT(no); HW_SDL1_LIBS="$old_sdl_libs"])
            LIBS="$old_LIBS"
        fi

        if test x"$have_sdlmain" = "xyes"; then
            AC_DEFINE(HAVE_SDLMAIN,,[Enable SDLmain replacement])
        fi
    fi
    CFLAGS="$old_cflags"
    LIBS="$old_LIBS"
fi
AC_SUBST(HW_SDL1_CFLAGS)
AC_SUBST(HW_SDL1_LIBS)


dnl - SDL2
dnl Check and setup SDL 2 compilation.

AM_CONDITIONAL(COMPILE_HW_SDL2, false)
HW_SDL2_CFLAGS=
HW_SDL2_LIBS=
if test x"$enable_hwsdl2" != "xno"; then
    dnl check for sdl2-config
    AC_CHECK_TOOLS(sdl2_config, sdl2-config, no)

    old_cflags=$CFLAGS
    old_LIBS="$LIBS"
    old_sdl_libs=$HW_SDL2_LIBS

    dnl First check for user supplied libs/cflags.
    dnl In none are given, try sdl2-config.
    dnl If no sdl2-config was found, try pkg-config.
    dnl If this fails, we assume that there are no extra CFLAGS
    dnl and that libSDL2 can be found in the default lib search path.
    if test x"$SDL2_LIBS" != "x" -o x"$SDL2_CFLAGS" != "x"; then
        HW_SDL2_CFLAGS="$CFLAGS $SDL2_CFLAGS"
        HW_SDL2_LIBS="$SDL2_LIBS"
    elif test x"$sdl2_config" != "xno"; then
        HW_SDL2_CFLAGS="$CFLAGS `$sdl2_config --cflags`"
        if test x"$enable_static" = "xyes"; then
            HW_SDL2_LIBS="`$sdl2_config --static-libs`"
        else
            HW_SDL2_LIBS="`$sdl2_config --libs`"
        fi
    elif $pkg_config --exists sdl2; then
        HW_SDL2_CFLAGS="$CFLAGS `$pkg_config --cflags sdl2`"
        if test x"$enable_static" = "xyes"; then
            HW_SDL2_LIBS="`$pkg_config --static --libs sdl2`"
        else
            HW_SDL2_LIBS="`$pkg_config --libs sdl2`"
        fi
    else
        HW_SDL2_LIBS="-lSDL2"
    fi

    CFLAGS="$HW_SDL2_CFLAGS"
    LIBS="$HW_SDL2_LIBS"

    dnl check for the SDL2/SDL.h header
    AS_UNSET(ac_cv_header_SDL_h)
    AC_CHECK_HEADERS(SDL2/SDL.h,[AC_CHECK_LIB(SDL2, SDL_CreateTexture,
                     [],
                     [CFLAGS=$old_cflags; break],$EXTRA_SDL2_LIBS)],
                     [CFLAGS=$old_cflags; break])
    LIBS="$old_LIBS"

    if test x"$ac_cv_lib_SDL2_SDL_CreateTexture" != "xyes"; then
        AC_MSG_WARN([SDL2 headers and/or libraries missing!])
    else
        AC_DEFINE(USE_HWSDL2,,[Enable SDL2 HW support.])
        AM_CONDITIONAL(COMPILE_HW_SDL2, true)
        have_sdl2=yes

        dnl check for SDL2_mixer
        AC_MSG_CHECKING(for the SDL2_mixer library)

        old_sdl_libs="$HW_SDL2_LIBS"
        if test x"$SDL2MIXER_LIBS" != "x"; then
            HW_SDL2_LIBS="$HW_SDL2_LIBS $SDL2MIXER_LIBS"
        elif $pkg_config --exists SDL2_mixer; then
            if test x"$enable_static" = "xyes"; then
                HW_SDL2_LIBS="`$pkg_config --static --libs SDL2_mixer`"
            else
                HW_SDL2_LIBS="`$pkg_config --libs SDL2_mixer`"
            fi
        else
            HW_SDL2_LIBS="$HW_SDL2_LIBS -lSDL2_mixer"
        fi
        LIBS="$old_LIBS $HW_SDL2_LIBS"
        AC_LINK_IFELSE(
            [AC_LANG_PROGRAM([#include "SDL2/SDL_mixer.h"], [Mix_LoadMUS(0)])],
            [AC_MSG_RESULT(yes); have_sdl2mixer=yes],
            [AC_MSG_RESULT(no); HW_SDL2_LIBS="$old_sdl_libs"])
        LIBS="$old_LIBS"

        if test x"$have_sdl2mixer" = "xyes"; then
            AC_DEFINE(HAVE_SDL2MIXER,,[Enable SDL2_mixer])
        else
            AC_MSG_WARN([SDL2_mixer not found, audio disabled!])
        fi

        AC_MSG_CHECKING(for the SDL2main library)
        old_sdl_libs="$HW_SDL2_LIBS"
        HW_SDL2_LIBS="$HW_SDL2_LIBS -lSDL2main -lSDL2"
        LIBS="$LIBS $HW_SDL2_LIBS"
        AC_LINK_IFELSE(
            [AC_LANG_PROGRAM([#include "SDL2/SDL_main.h"
                     int main(int argc, char *argv[])
                     { return 0; }
                     #undef main
                     #define main something_else],
                     [return 0;])],
            [AC_MSG_RESULT(yes); have_sdl2main=yes],
            [AC_MSG_RESULT(no); HW_SDL2_LIBS="$old_sdl_libs"])
        LIBS="$old_LIBS"
        if test x"$build_as_lib" = "xyes"; then
            HW_SDL2_LIBS="$old_sdl_libs"
            have_sdl2main=yes
        fi

        if test x"$have_sdl2main" = "xyes"; then
            AC_DEFINE(HAVE_SDL2MAIN,,[Enable SDL2main replacement])
        fi
    fi
    CFLAGS="$old_cflags"
    LIBS="$old_LIBS"
fi
AC_SUBST(HW_SDL2_CFLAGS)
AC_SUBST(HW_SDL2_LIBS)


dnl - SDL3
dnl Check and setup SDL 3 compilation.

AM_CONDITIONAL(COMPILE_HW_SDL3, false)
HW_SDL3_CFLAGS=
HW_SDL3_LIBS=
if test x"$enable_hwsdl3" != "xno"; then
    old_cflags=$CFLAGS
    old_LIBS="$LIBS"
    old_sdl_libs=$HW_SDL3_LIBS

    if test x"$SDL3_LIBS" != "x" -o x"$SDL3_CFLAGS" != "x"; then
        HW_SDL3_CFLAGS="$CFLAGS $SDL3_CFLAGS"
        HW_SDL3_LIBS="$SDL3_LIBS"
    elif $pkg_config --exists sdl3; then
        HW_SDL3_CFLAGS="$CFLAGS `$pkg_config --cflags sdl3`"
        if test x"$enable_static" = "xyes"; then
            HW_SDL3_LIBS="`$pkg_config --static --libs sdl3`"
        else
            HW_SDL3_LIBS="`$pkg_config --libs sdl3`"
        fi
    else
        HW_SDL3_LIBS="-lSDL3"
    fi

    CFLAGS="$HW_SDL3_CFLAGS"
    LIBS="$HW_SDL3_LIBS"

    AS_UNSET(ac_cv_header_SDL3_SDL_h)
    AC_CHECK_HEADERS(SDL3/SDL.h,[AC_CHECK_LIB(SDL3, SDL_CreateTexture,
                     [],
                     [CFLAGS=$old_cflags; break],$EXTRA_SDL3_LIBS)],
                     [CFLAGS=$old_cflags; break])
    LIBS="$old_LIBS"

    if test x"$ac_cv_lib_SDL3_SDL_CreateTexture" != "xyes"; then
        AC_MSG_WARN([SDL3 headers and/or libraries missing!])
    else
        AC_DEFINE(USE_HWSDL3,,[Enable SDL3 HW support.])
        AM_CONDITIONAL(COMPILE_HW_SDL3, true)
        have_sdl3=yes

        dnl check for SDL3_mixer
        AC_MSG_CHECKING(for the SDL3_mixer library)

        old_sdl_libs="$HW_SDL3_LIBS"
        if test x"$SDL3MIXER_LIBS" != "x"; then
            HW_SDL3_LIBS="$HW_SDL3_LIBS $SDL3MIXER_LIBS"
        elif $pkg_config --exists SDL3_mixer; then
            if test x"$enable_static" = "xyes"; then
                HW_SDL3_LIBS="`$pkg_config --static --libs SDL3_mixer`"
            else
                HW_SDL3_LIBS="`$pkg_config --libs SDL3_mixer`"
            fi
        else
            HW_SDL3_LIBS="$HW_SDL3_LIBS -lSDL3_mixer"
        fi
        LIBS="$old_LIBS $HW_SDL3_LIBS"

        AC_TRY_LINK([#include <SDL3_mixer/SDL_mixer.h>],
                    [MIX_Init()],
                    [AC_MSG_RESULT(yes);
                     have_sdl3mixer=yes],
                    [AC_MSG_RESULT(no);
                     HW_SDL3_LIBS="$old_sdl_libs"])

        LIBS="$old_LIBS"

        if test x"$have_sdl3mixer" = "xyes"; then
            AC_DEFINE(HAVE_SDL3MIXER,,[Enable SDL3_mixer])
        else
            AC_MSG_WARN([SDL3_mixer not found, audio disabled!])
        fi
    fi
    CFLAGS="$old_cflags"
    LIBS="$old_LIBS"
fi
AC_SUBST(HW_SDL3_CFLAGS)
AC_SUBST(HW_SDL3_LIBS)


dnl - Allegro 4
dnl Check and setup Allegro 4 compilation.

AM_CONDITIONAL(COMPILE_HW_ALLEG4, false)
HW_ALLEG4_LIBS=
if test x"$enable_hwalleg4" != "xno"; then
    old_LIBS="$LIBS"

    dnl check for the allegro.h header
    AC_CHECK_HEADERS(allegro.h,[AC_CHECK_LIB(alleg, allegro_exit,
                     [],
                     [break],$EXTRA_ALLEG4_LIBS)],
                     [break])

    if test x"$ac_cv_lib_alleg_allegro_exit" != "xyes"; then
        AC_MSG_WARN([Allegro 4 headers and/or libraries missing!])
    else
        AC_MSG_CHECKING(for Allegro version 4)
        AC_LINK_IFELSE(
            [AC_LANG_PROGRAM([#include "allegro.h"
                    #if ALLEGRO_VERSION != 4
                    #error "not version 4"
                    #endif
                    #undef main
                    ], [return 0;])],
            [AC_MSG_RESULT(yes); have_alleg4=yes],
            [AC_MSG_RESULT(no); have_alleg4=no])
        LIBS="$old_LIBS"

        if test x"$have_alleg4" = "xyes"; then
            AC_DEFINE(USE_HWALLEG4,,[Enable Allegro 4 HW support.])
            AM_CONDITIONAL(COMPILE_HW_ALLEG4, true)
            HW_ALLEG4_LIBS="-lalleg"
        else
            AC_MSG_WARN([Allegro is not version 4!])
        fi
    fi

    LIBS="$old_LIBS"
fi
AC_SUBST(HW_ALLEG4_LIBS)


dnl - Win32 (WinAPI) backend, only for windows hosts

AM_CONDITIONAL(COMPILE_HW_WIN32, false)
HW_WIN32_CFLAGS=
HW_WIN32_LIBS=
if test x"$is_win32" = "xyes" -a x"$enable_hwwin32" != "xno"; then
    old_LIBS="$LIBS"
    LIBS="$LIBS -lgdi32 -luser32 -lwinmm"
    AC_MSG_CHECKING(for win32 GDI/waveOut/MCI)
    AC_TRY_LINK([#include <windows.h>
                 #include <mmsystem.h>],
                [CreateDIBSection(0, NULL, 0, NULL, NULL, 0);
                 waveOutOpen(0, 0, NULL, 0, 0, 0);
                 mciSendString(0, 0, 0, 0);],
                [AC_MSG_RESULT(yes);
                 have_hwwin32=yes],
                [AC_MSG_RESULT(no);
                 have_hwwin32=no])
    LIBS="$old_LIBS"

    if test x"$have_hwwin32" = "xyes"; then
        AC_DEFINE(USE_HWWIN32,,[Enable Win32 (WinAPI) HW support.])
        AM_CONDITIONAL(COMPILE_HW_WIN32, true)
        HW_WIN32_LIBS="-lgdi32 -luser32 -lwinmm"
        have_win32hw=yes
    else
        AC_MSG_WARN([Win32 GDI/waveOut/MCI not found, win32 backend disabled!])
    fi
fi
AC_SUBST(HW_WIN32_CFLAGS)
AC_SUBST(HW_WIN32_LIBS)


dnl - X11
dnl Check and setup X11 compilation.

AM_CONDITIONAL(COMPILE_HW_X11, false)
HW_X11_CFLAGS=
HW_X11_LIBS=
if test x"$enable_hwx11" != "xno"; then
    old_LIBS="$LIBS"
    HW_X11_LIBS="-lX11 -lXext"
    LIBS="$HW_X11_LIBS"

    dnl check for the X11/Xlib.h header
    AC_CHECK_HEADERS(X11/Xlib.h,[AC_CHECK_LIB(X11, XOpenDisplay,
                     [],
                     [break],$EXTRA_X11_LIBS)],
                     [break])
    LIBS="$old_LIBS"

    if test x"$ac_cv_lib_X11_XOpenDisplay" != "xyes"; then
        AC_MSG_WARN([X11 headers and/or libraries missing!])
    else
        AC_DEFINE(USE_X11,,[Enable Xorg HW support.])
        AM_CONDITIONAL(COMPILE_HW_X11, true)
        have_x11=yes
    fi
fi
AC_SUBST(HW_X11_LIBS)
AC_SUBST(HW_X11_CFLAGS)


dnl - build exe opions

if test x"$enable_uiclassic" != "xno"; then
    AM_CONDITIONAL(COMPILE_UICLASSIC, true)
    if test x"$have_sdl1" = "xyes"; then
        AM_CONDITIONAL(COMPILE_UICLASSIC_SDL1, true)
        have_classic_hw=yes
    else
        AM_CONDITIONAL(COMPILE_UICLASSIC_SDL1, false)
    fi
    if test x"$have_sdl2" = "xyes"; then
        AM_CONDITIONAL(COMPILE_UICLASSIC_SDL2, true)
        have_classic_hw=yes
    else
        AM_CONDITIONAL(COMPILE_UICLASSIC_SDL2, false)
    fi
    if test x"$have_sdl3" = "xyes"; then
        AM_CONDITIONAL(COMPILE_UICLASSIC_SDL3, true)
        have_classic_hw=yes
    else
        AM_CONDITIONAL(COMPILE_UICLASSIC_SDL3, false)
    fi
    if test x"$have_alleg4" = "xyes"; then
        AM_CONDITIONAL(COMPILE_UICLASSIC_ALLEG4, true)
        have_classic_hw=yes
    else
        AM_CONDITIONAL(COMPILE_UICLASSIC_ALLEG4, false)
    fi
    if test x"$have_x11" = "xyes"; then
        AM_CONDITIONAL(COMPILE_UICLASSIC_X11, true)
        have_classic_hw=yes
    else
        AM_CONDITIONAL(COMPILE_UICLASSIC_X11, false)
    fi
    if test x"$have_win32hw" = "xyes"; then
        AM_CONDITIONAL(COMPILE_UICLASSIC_WIN32, true)
        have_classic_hw=yes
    else
        AM_CONDITIONAL(COMPILE_UICLASSIC_WIN32, false)
    fi
else
    AM_CONDITIONAL(COMPILE_UICLASSIC, false)
    AM_CONDITIONAL(COMPILE_UICLASSIC_SDL1, false)
    AM_CONDITIONAL(COMPILE_UICLASSIC_SDL2, false)
    AM_CONDITIONAL(COMPILE_UICLASSIC_SDL3, false)
    AM_CONDITIONAL(COMPILE_UICLASSIC_ALLEG4, false)
    AM_CONDITIONAL(COMPILE_UICLASSIC_X11, false)
    AM_CONDITIONAL(COMPILE_UICLASSIC_WIN32, false)
fi

if test x"$enable_tools" != "xno"; then
    AM_CONDITIONAL(COMPILE_TOOLS, true)
    if test x"$have_sdl1" = "xyes"; then
        AM_CONDITIONAL(COMPILE_TOOLS_SDL1, true)
    else
        AM_CONDITIONAL(COMPILE_TOOLS_SDL1, false)
    fi
    if test x"$have_sdl2" = "xyes"; then
        AM_CONDITIONAL(COMPILE_TOOLS_SDL2, true)
    else
        AM_CONDITIONAL(COMPILE_TOOLS_SDL2, false)
    fi
    if test x"$have_sdl3" = "xyes"; then
        AM_CONDITIONAL(COMPILE_TOOLS_SDL3, true)
    else
        AM_CONDITIONAL(COMPILE_TOOLS_SDL3, false)
    fi
    if test x"$have_alleg4" = "xyes"; then
        AM_CONDITIONAL(COMPILE_TOOLS_ALLEG4, true)
    else
        AM_CONDITIONAL(COMPILE_TOOLS_ALLEG4, false)
    fi
    if test x"$have_x11" = "xyes"; then
        AM_CONDITIONAL(COMPILE_TOOLS_X11, true)
    else
        AM_CONDITIONAL(COMPILE_TOOLS_X11, false)
    fi
    if test x"$have_win32hw" = "xyes"; then
        AM_CONDITIONAL(COMPILE_TOOLS_WIN32, true)
    else
        AM_CONDITIONAL(COMPILE_TOOLS_WIN32, false)
    fi
else
    AM_CONDITIONAL(COMPILE_TOOLS, false)
    AM_CONDITIONAL(COMPILE_TOOLS_SDL1, false)
    AM_CONDITIONAL(COMPILE_TOOLS_SDL2, false)
    AM_CONDITIONAL(COMPILE_TOOLS_SDL3, false)
    AM_CONDITIONAL(COMPILE_TOOLS_ALLEG4, false)
    AM_CONDITIONAL(COMPILE_TOOLS_X11, false)
    AM_CONDITIONAL(COMPILE_TOOLS_WIN32, false)
fi

if test x"$enable_uiclassic" != "xno" -a x"$have_classic_hw" != "xyes"; then
    AC_MSG_ERROR([classic UI enabled but no suitable HW library found!])
fi

dnl - finish up

AC_SUBST(HAVE_READLINE)
AC_SUBST(EXTRA_SDL1_LIBS)
AC_SUBST(EXTRA_SDL2_LIBS)
AC_SUBST(EXTRA_SDL3_LIBS)
AC_SUBST(EXTRA_ALLEG4_LIBS)
AC_SUBST(EXTRA_X11_LIBS)
AC_CONFIG_HEADERS([src/config.h])
AC_CONFIG_FILES([Makefile
                 doc/Makefile
                 src/Makefile
                 src/game/Makefile
                 src/ui/Makefile
                 src/ui/classic/Makefile
                 src/ui/nop/Makefile
                 src/hw/Makefile
                 src/hw/nop/Makefile
                 src/hw/sdl/Makefile
                 src/hw/sdl2/Makefile
                 src/hw/sdl3/Makefile
                 src/hw/alleg/Makefile
                 src/hw/x11/Makefile
                 src/hw/win32/Makefile
                ])
AC_OUTPUT

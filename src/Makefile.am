if !BUILD_AS_LIB
bin_PROGRAMS =

if COMPILE_UICLASSIC
if COMPILE_UICLASSIC_SDL1
bin_PROGRAMS += 1oom_classic_sdl1
endif
if COMPILE_UICLASSIC_SDL2
bin_PROGRAMS += 1oom_classic_sdl2
endif
if COMPILE_UICLASSIC_SDL3
bin_PROGRAMS += 1oom_classic_sdl3
endif
if COMPILE_UICLASSIC_ALLEG4
bin_PROGRAMS += 1oom_classic_alleg4
endif
if COMPILE_UICLASSIC_X11
bin_PROGRAMS += 1oom_classic_x11
endif
if COMPILE_UICLASSIC_WIN32
bin_PROGRAMS += 1oom_classic_win32
endif
endif

if COMPILE_TOOLS
bin_PROGRAMS += 1oom_saveconv
if COMPILE_TOOLS_SDL1
bin_PROGRAMS += 1oom_lbxview_sdl1
endif
if COMPILE_TOOLS_SDL2
bin_PROGRAMS += 1oom_lbxview_sdl2
endif
if COMPILE_TOOLS_SDL3
bin_PROGRAMS += 1oom_lbxview_sdl3
endif
if COMPILE_TOOLS_ALLEG4
bin_PROGRAMS += 1oom_lbxview_alleg4
endif
if COMPILE_TOOLS_X11
bin_PROGRAMS += 1oom_lbxview_x11
endif
if COMPILE_TOOLS_WIN32
bin_PROGRAMS += 1oom_lbxview_win32
endif
endif
endif

SUBDIRS = hw ui game
DIST_SUBDIRS = hw ui game

util_sources = \
    bits.h \
    boolvec.h \
    comp.h \
    hw.c \
    hw.h \
    lbx.c \
    lbx.h \
    lib.c \
    lib.h \
    log.c \
    log.h \
    main.c \
    main.h \
    md5.c \
    md5.h \
    options.c \
    options.h \
    os.c \
    os.h \
    rnd.c \
    rnd.h \
    types.h \
    ui.h \
    util.c \
    util.h \
    util_math.c \
    util_math.h

gui_sources = \
    font8x8.c \
    font8x8.h \
    font8x8_draw.c \
    font8x8_draw.h \
    gfxaux.c \
    gfxaux.h \
    kbd.c \
    kbd.h \
    lbxfont.c \
    lbxfont.h \
    lbxgfx.c \
    lbxgfx.h \
    lbxpal.c \
    lbxpal.h \
    mouse.c \
    mouse.h \
    vgabuf.c \
    vgabuf.h \
    vgapal.c \
    vgapal.h

audio_sources = \
    fmt_id.h \
    fmt_mus.c \
    fmt_mus.h \
    fmt_sfx.c \
    fmt_sfx.h

AM_CPPFLAGS = \
    -I$(top_srcdir)/src

game_lib = $(top_builddir)/src/game/libgame.a
gamemain_lib = $(top_builddir)/src/game/libgamemain.a
hwnop_lib = $(top_builddir)/src/hw/nop/libhwnop.a

uiclassic_lib = $(top_builddir)/src/ui/classic/libuiclassic.a
hwsdl1_lib = $(top_builddir)/src/hw/sdl/libhwsdl1.a
1oom_classic_sdl1_libs = $(gamemain_lib) $(game_lib) $(uiclassic_lib) $(game_lib) $(hwsdl1_lib)
1oom_classic_sdl1_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
1oom_classic_sdl1_LDADD = $(1oom_classic_sdl1_libs) @HW_SDL1_LIBS@ @EXTRA_SDL1_LIBS@ @SAMPLERATE_LIBS@
1oom_classic_sdl1_DEPENDENCIES = $(1oom_classic_sdl1_libs)

uinop_lib = $(top_builddir)/src/ui/nop/libuinop.a
1oom_lbxview_sdl1_libs = $(hwsdl1_lib) $(uinop_lib)
1oom_lbxview_sdl1_SOURCES = lbxview.c $(audio_sources) $(gui_sources) $(util_sources)
1oom_lbxview_sdl1_LDADD = $(1oom_lbxview_sdl1_libs) @HW_SDL1_LIBS@ @EXTRA_SDL1_LIBS@ @SAMPLERATE_LIBS@
1oom_lbxview_sdl1_DEPENDENCIES = $(1oom_lbxview_sdl1_libs)

hwsdl2_lib = $(top_builddir)/src/hw/sdl2/libhwsdl2.a
1oom_classic_sdl2_libs = $(gamemain_lib) $(game_lib) $(uiclassic_lib) $(game_lib) $(hwsdl2_lib)
1oom_classic_sdl2_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
1oom_classic_sdl2_LDADD = $(1oom_classic_sdl2_libs) @HW_SDL2_LIBS@ @EXTRA_SDL2_LIBS@ @SAMPLERATE_LIBS@
1oom_classic_sdl2_DEPENDENCIES = $(1oom_classic_sdl2_libs)

1oom_lbxview_sdl2_libs = $(hwsdl2_lib) $(uinop_lib)
1oom_lbxview_sdl2_SOURCES = lbxview.c $(audio_sources) $(gui_sources) $(util_sources)
1oom_lbxview_sdl2_LDADD = $(1oom_lbxview_sdl2_libs) @HW_SDL2_LIBS@ @EXTRA_SDL2_LIBS@ @SAMPLERATE_LIBS@
1oom_lbxview_sdl2_DEPENDENCIES = $(1oom_lbxview_sdl2_libs)

hwsdl3_lib = $(top_builddir)/src/hw/sdl3/libhwsdl3.a
1oom_classic_sdl3_libs = $(gamemain_lib) $(game_lib) $(uiclassic_lib) $(game_lib) $(hwsdl3_lib)
1oom_classic_sdl3_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
1oom_classic_sdl3_LDADD = $(1oom_classic_sdl3_libs) @HW_SDL3_LIBS@ @EXTRA_SDL3_LIBS@ @SAMPLERATE_LIBS@
1oom_classic_sdl3_DEPENDENCIES = $(1oom_classic_sdl3_libs)

1oom_lbxview_sdl3_libs = $(hwsdl3_lib) $(uinop_lib)
1oom_lbxview_sdl3_SOURCES = lbxview.c $(audio_sources) $(gui_sources) $(util_sources)
1oom_lbxview_sdl3_LDADD = $(1oom_lbxview_sdl3_libs) @HW_SDL3_LIBS@ @EXTRA_SDL3_LIBS@ @SAMPLERATE_LIBS@
1oom_lbxview_sdl3_DEPENDENCIES = $(1oom_lbxview_sdl3_libs)

hwalleg4_lib = $(top_builddir)/src/hw/alleg/libhwalleg4.a
1oom_classic_alleg4_libs = $(gamemain_lib) $(game_lib) $(uiclassic_lib) $(game_lib) $(hwalleg4_lib)
1oom_classic_alleg4_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
1oom_classic_alleg4_LDADD = $(1oom_classic_alleg4_libs) @HW_ALLEG4_LIBS@ @EXTRA_ALLEG4_LIBS@ @SAMPLERATE_LIBS@
1oom_classic_alleg4_DEPENDENCIES = $(1oom_classic_alleg4_libs)

1oom_lbxview_alleg4_libs = $(hwalleg4_lib) $(uinop_lib)
1oom_lbxview_alleg4_SOURCES = lbxview.c $(audio_sources) $(gui_sources) $(util_sources)
1oom_lbxview_alleg4_LDADD = $(1oom_lbxview_alleg4_libs) @HW_ALLEG4_LIBS@ @EXTRA_ALLEG4_LIBS@ @SAMPLERATE_LIBS@
1oom_lbxview_alleg4_DEPENDENCIES = $(1oom_lbxview_alleg4_libs)

hwx11_lib = $(top_builddir)/src/hw/x11/libx11.a
1oom_classic_x11_libs = $(gamemain_lib) $(game_lib) $(uiclassic_lib) $(game_lib) $(hwx11_lib)
1oom_classic_x11_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
1oom_classic_x11_LDADD = $(1oom_classic_x11_libs) @HW_X11_LIBS@ @EXTRA_X11_LIBS@ @SAMPLERATE_LIBS@
1oom_classic_x11_DEPENDENCIES = $(1oom_classic_x11_libs)

1oom_lbxview_x11_libs = $(hwx11_lib) $(uinop_lib)
1oom_lbxview_x11_SOURCES = lbxview.c $(audio_sources) $(gui_sources) $(util_sources)
1oom_lbxview_x11_LDADD = $(1oom_lbxview_x11_libs) @HW_X11_LIBS@ @EXTRA_X11_LIBS@ @SAMPLERATE_LIBS@
1oom_lbxview_x11_DEPENDENCIES = $(1oom_lbxview_x11_libs)

hwwin32_lib = $(top_builddir)/src/hw/win32/libhwwin32.a
1oom_classic_win32_libs = $(gamemain_lib) $(game_lib) $(uiclassic_lib) $(game_lib) $(hwwin32_lib)
1oom_classic_win32_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
1oom_classic_win32_LDADD = $(1oom_classic_win32_libs) @HW_WIN32_LIBS@ @SAMPLERATE_LIBS@
1oom_classic_win32_DEPENDENCIES = $(1oom_classic_win32_libs)

1oom_lbxview_win32_libs = $(hwwin32_lib) $(uinop_lib)
1oom_lbxview_win32_SOURCES = lbxview.c $(audio_sources) $(gui_sources) $(util_sources)
1oom_lbxview_win32_LDADD = $(1oom_lbxview_win32_libs) @HW_WIN32_LIBS@ @SAMPLERATE_LIBS@
1oom_lbxview_win32_DEPENDENCIES = $(1oom_lbxview_win32_libs)

1oom_saveconv_libs = $(game_lib) $(hwnop_lib) $(uinop_lib)
1oom_saveconv_SOURCES = saveconv.c lib.c log.c options.c os.c util.c
1oom_saveconv_LDADD = $(1oom_saveconv_libs)
1oom_saveconv_DEPENDENCIES = $(1oom_saveconv_libs)

if BUILD_AS_LIB
noinst_PROGRAMS = libmain.so
libmain_so_SOURCES = $(audio_sources) $(gui_sources) $(util_sources)
libmain_so_LDFLAGS = -shared -Wl,-soname,libmain.so -Wl,--no-undefined
libmain_so_LDADD = $(1oom_classic_sdl2_libs) @HW_SDL2_LIBS@ @EXTRA_SDL2_LIBS@ @SAMPLERATE_LIBS@
libmain_so_DEPENDENCIES = $(1oom_classic_sdl2_libs)
endif


.PHONY: libui libhw libgame libgamemain

libhw:
	(cd hw && $(MAKE))
libui:
	(cd ui && $(MAKE))
libgame:
	(cd game && $(MAKE) libgame.a)
libgamemain:
	(cd game && $(MAKE) libgamemain.a)

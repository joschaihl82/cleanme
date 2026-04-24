# Project metadata
PROJECT_NAME=    gnome-disk-utility
PROJECT_VERSION= 42.0

# Installation paths
PREFIX?=         /usr/local
BINDIR?=         ${PREFIX}/bin
DATADIR?=        ${PREFIX}/share
LIBEXECDIR?=     ${PREFIX}/libexec
LOCALEDIR?=      ${DATADIR}/locale
MANDIR?=         ${PREFIX}/man
SYSCONFDIR?=     /etc

# Feature toggles
LOGIND?=         none
GSD_PLUGIN?=     false
MAN?=            true
BUILD_TYPE?=     debugoptimized

# Tools
CC?=             cc
PKG_CONFIG?=     pkg-config
PYTHON?=         python3
ECHO?=           printf

# Source layout
SUBDIRS=         src/libgdu src/disks src/disk-image-mounter data po
.if ${GSD_PLUGIN} == "true"
SUBDIRS+=        src/notify
.endif
.if ${MAN} == "true"
SUBDIRS+=        doc/man
.endif

# Compiler flags
CFLAGS?=         -O2 -pipe
CFLAGS+=         -I. -Isrc

# Debug-oriented warnings
.if ${BUILD_TYPE:M*debug*}
WARN_FLAGS=      -fno-strict-aliasing -Wcast-align -Wdeclaration-after-statement \
                 -Wformat=2 -Winit-self -Winline -Wmissing-declarations \
                 -Wmissing-format-attribute -Wmissing-include-dirs \
                 -Wmissing-noreturn -Wmissing-prototypes -Wnested-externs \
                 -Wold-style-definition -Wpacked -Wredundant-decls -Wshadow \
                 -Wsign-compare -Wstrict-aliasing -Wstrict-prototypes \
                 -Wswitch-default -Wswitch-enum -Wundef -Wwrite-strings
CFLAGS+=         ${WARN_FLAGS}
.endif

# Dependencies
PKG_DEPS=        dvdread gio-unix-2.0 gmodule-2.0 gtk+-3.0 libcanberra-gtk3 \
                 libhandy-1 liblzma libnotify libsecret-1 pwquality udisks2

# Use != for immediate shell execution in BSD Make
PKG_CFLAGS!=     ${PKG_CONFIG} --cflags ${PKG_DEPS} 2>/dev/null || echo ""
PKG_LIBS!=       ${PKG_CONFIG} --libs ${PKG_DEPS} 2>/dev/null || echo ""
M_LIBS!=         ${PKG_CONFIG} --libs libm 2>/dev/null || echo "-lm"

# Derived variables (evaluated at use time)
ALL_CFLAGS=      ${CFLAGS} ${PKG_CFLAGS}
ALL_LDFLAGS=     ${PKG_LIBS} ${M_LIBS}

CONFIG_H=        config.h

# --- Targets ---

all: ${CONFIG_H} subdirs

# Improved config.h generation
${CONFIG_H}:
	@echo "Generating ${CONFIG_H}..."
	@printf "/* Generated config.h */\n" > ${.TARGET}
	@printf "#define PACKAGE_VERSION \"${PROJECT_VERSION}\"\n" >> ${.TARGET}
	@printf "#define GETTEXT_PACKAGE \"${PROJECT_NAME}\"\n" >> ${.TARGET}
.if ${LOGIND} != "none"
	@printf "#define HAVE_LOGIND 1\n" >> ${.TARGET}
.else
	@printf "/* #undef HAVE_LOGIND */\n" >> ${.TARGET}
.endif

# Recurse using a standard BSD loop
subdirs:
.for d in ${SUBDIRS}
	@if [ -d ${.CURDIR}/${d} ]; then \
		cd ${.CURDIR}/${d} && ${MAKE} all; \
	fi
.endfor

install: all
	@mkdir -p ${DESTDIR}${BINDIR} ${DESTDIR}${LIBEXECDIR}
.for d in ${SUBDIRS}
	@if [ -d ${.CURDIR}/${d} ]; then \
		cd ${.CURDIR}/${d} && ${MAKE} install DESTDIR=${DESTDIR} PREFIX=${PREFIX}; \
	fi
.endfor
	@if [ -x meson_post_install.py ]; then \
		${PYTHON} meson_post_install.py ${DESTDIR}${DATADIR} ${DATADIR}/glib-2.0/schemas; \
	fi

clean:
.for d in ${SUBDIRS}
	@if [ -d ${.CURDIR}/${d} ]; then \
		cd ${.CURDIR}/${d} && ${MAKE} clean; \
	fi
.endfor
	rm -f ${CONFIG_H}

show:
	@${ECHO} "\nConfiguration for ${PROJECT_NAME} ${PROJECT_VERSION}\n"
	@${ECHO} "Prefix:     ${PREFIX}\n"
	@${ECHO} "Logind:     ${LOGIND}\n"
	@${ECHO} "GSD Plugin: ${GSD_PLUGIN}\n"
	@${ECHO} "CFlags:     ${ALL_CFLAGS}\n"

.PHONY: all subdirs install clean show

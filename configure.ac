# Process this file with autoconf to produce a configure script.
AC_PREREQ([2.69])
AC_INIT([scim-skk], [1.0.0], [https://github.com/scim-im/scim-skk/issues])
AC_CONFIG_SRCDIR([src/scim_skk_imengine.cpp])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_AUX_DIR([build-aux])
AC_CONFIG_MACRO_DIR([m4])

AM_INIT_AUTOMAKE([foreign])

AM_GNU_GETTEXT_VERSION([0.21])
AM_GNU_GETTEXT([external])

GETTEXT_PACKAGE=scim-skk
AC_SUBST(GETTEXT_PACKAGE)
AC_DEFINE_UNQUOTED(GETTEXT_PACKAGE,"$GETTEXT_PACKAGE", [The gettext domain])

LT_INIT([dlopen disable-static])

# Checks for programs.
AC_PROG_CXX
AC_PROG_CC
AC_PROG_AWK
AC_LANG([C++])

SCIM_VERSION=1.5.0
AC_SUBST(SCIM_VERSION)

PKG_CHECK_MODULES(SCIM, [scim >= $SCIM_VERSION])

# The setup module is a GTK4 plugin for the SCIM setup tool.
PKG_CHECK_MODULES(SCIM_GTKUTILS, [scim-gtkutils >= $SCIM_VERSION],
                  [SCIM_HAS_GTKUTILS=yes], [SCIM_HAS_GTKUTILS=no])
AM_CONDITIONAL(SCIM_BUILD_SETUP, [test "$SCIM_HAS_GTKUTILS" = "yes"])

# libtool option to control which symbols are exported
# right now, symbols starting with _ are not exported
LIBTOOL_EXPORT_OPTIONS='-export-symbols-regex "^[[^_]].*"'
AC_SUBST(LIBTOOL_EXPORT_OPTIONS)

# Extra args.
AC_ARG_ENABLE(debug,
    AS_HELP_STRING([--enable-debug], [turn on debugging]),
    [], [enable_debug=no])
if test "x$enable_debug" = "xyes"; then
  CFLAGS="$CFLAGS -g"
  CXXFLAGS="$CXXFLAGS -g"
  SCIM_DEBUG_FLAGS="-DENABLE_DEBUG=1"
else
  SCIM_DEBUG_FLAGS=""
fi
AC_SUBST(SCIM_DEBUG_FLAGS)

SCIM_ICONDIR=`$PKG_CONFIG --variable=icondir scim`
SCIM_MODULEDIR=`$PKG_CONFIG --variable=moduledir scim`

if test "x$SCIM_ICONDIR" = "x"; then
  SCIM_ICONDIR=${datadir}/scim/icons
fi

if test "x$SCIM_MODULEDIR" = "x"; then
  SCIM_MODULEDIR=${libdir}/scim-1.0
fi

SCIM_SKK_DATADIR=${datadir}/scim/SKK

AC_SUBST(SCIM_ICONDIR)
AC_SUBST(SCIM_MODULEDIR)
AC_SUBST(SCIM_SKK_DATADIR)

AC_CONFIG_FILES([
Makefile
po/Makefile.in
src/Makefile
data/Makefile
])

AC_OUTPUT

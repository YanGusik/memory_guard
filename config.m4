PHP_ARG_ENABLE([memory_guard],
  [whether to enable memory_guard],
  [AS_HELP_STRING([--enable-memory_guard], [Enable memory_guard])])

if test "$PHP_MEMORY_GUARD" != "no"; then
  PHP_NEW_EXTENSION(memory_guard, memory_guard.c, $ext_shared)
fi
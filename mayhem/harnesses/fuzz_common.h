/* Shared helpers for the flatpak libFuzzer harnesses (mayhem/harnesses). */
#pragma once
#include <glib.h>
#include <gio/gio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Scratch directory under $TMPDIR (fallback /tmp), created once per process. Mayhem mounts the image
 * read-only, so nothing may be written under /mayhem. */
static const char *
fuzz_scratch_dir (void)
{
  static char *dir = NULL;
  if (dir == NULL)
    {
      const char *t = g_getenv ("TMPDIR");
      char *tmpl = g_build_filename (t && *t ? t : "/tmp", "flatpak-fuzz-XXXXXX", NULL);
      dir = g_mkdtemp (tmpl);
      if (dir == NULL)
        abort ();
      /* Keep flatpak/glib away from the real $HOME and system dirs. */
      g_setenv ("HOME", dir, TRUE);
      g_setenv ("XDG_DATA_HOME", dir, TRUE);
      g_setenv ("XDG_CONFIG_HOME", dir, TRUE);
      g_setenv ("XDG_CACHE_HOME", dir, TRUE);
      g_setenv ("FLATPAK_DOWNLOAD_TMPDIR", dir, TRUE);
      g_setenv ("G_SLICE", "always-malloc", TRUE);
    }
  return dir;
}

/* Copy the input to a NUL-terminated heap string (callers' parsers take C strings). */
static char *
fuzz_strndup (const uint8_t *data, size_t size)
{
  char *s = g_malloc (size + 1);
  memcpy (s, data, size);
  s[size] = '\0';
  return s;
}

/* Write the input to <scratch>/<name>; returns the path (free with g_free). */
static char *
fuzz_write_file (const char *name, const uint8_t *data, size_t size)
{
  char *path = g_build_filename (fuzz_scratch_dir (), name, NULL);
  if (!g_file_set_contents (path, (const char *) data, size, NULL))
    abort ();
  return path;
}

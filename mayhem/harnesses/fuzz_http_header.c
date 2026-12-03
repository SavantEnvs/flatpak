/* Registry HTTP response headers: flatpak_parse_http_header_param_list (WWW-Authenticate params) and
 * flatpak_parse_http_time (Date/Last-Modified/Expires cache headers) from flatpak-uri.c.
 * (flatpak's GUri copy is compiled out on GLib >= 2.66, so URI parsing is GLib's, not fuzzed here.) */
#include "flatpak-uri-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  g_autofree char *s = fuzz_strndup (data, size);
  g_autoptr(GHashTable) params = flatpak_parse_http_header_param_list (s);
  g_autoptr(GDateTime) t = flatpak_parse_http_time (s);
  if (t != NULL)
    {
      g_autofree char *f = flatpak_format_http_date (t);
    }
  return 0;
}

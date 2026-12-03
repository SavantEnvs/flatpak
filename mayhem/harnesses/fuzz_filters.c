/* Remote filter files (flatpak remote-add --filter): flatpak_parse_filters (glob -> GRegex) and
 * flatpak_filters_allow_ref against a few refs (flatpak-utils.c). */
#include "flatpak-utils-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  g_autofree char *s = fuzz_strndup (data, size);
  g_autoptr(GRegex) allow = NULL, deny = NULL;
  g_autoptr(GError) error = NULL;
  if (!flatpak_parse_filters (s, &allow, &deny, &error))
    return 0;
  (void) flatpak_filters_allow_ref (allow, deny, "app/org.test.Hello/x86_64/stable");
  (void) flatpak_filters_allow_ref (allow, deny, "runtime/org.freedesktop.Platform.GL.default/aarch64/23.08");
  (void) flatpak_filters_allow_ref (allow, deny, "runtime/org.test.Hello.Locale/x86_64/stable");
  return 0;
}

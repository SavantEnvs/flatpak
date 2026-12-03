/* Appstream / appdata XML: flatpak_xml_parse (GMarkup tree builder, optional gzip) + flatpak_xml_find,
 * and flatpak_parse_appdata (component name/summary/version/license/content-rating extraction).
 * First byte: bit0 = gzip-compressed stream, bit1 = run flatpak_parse_appdata instead. */
#include "flatpak-xml-utils-private.h"
#include "flatpak-appdata-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (size < 1)
    return -1;
  uint8_t sel = data[0];
  data++, size--;
  g_autoptr(GError) error = NULL;

  if (sel & 2)
    {
      g_autofree char *s = fuzz_strndup (data, size);
      g_autoptr(GHashTable) names = NULL, comments = NULL, rating = NULL;
      g_autofree char *version = NULL, *license = NULL, *rtype = NULL;
      (void) flatpak_parse_appdata (s, "org.test.Hello", &names, &comments, &version, &license, &rtype, &rating);
    }
  else
    {
      g_autoptr(GInputStream) in = g_memory_input_stream_new_from_data (g_memdup2 (data, size), size, g_free);
      g_autoptr(FlatpakXml) root = flatpak_xml_parse (in, sel & 1, NULL, &error);
      if (root != NULL)
        {
          FlatpakXml *prev = NULL;
          FlatpakXml *components = flatpak_xml_find (root, "components", &prev);
          if (components != NULL)
            (void) flatpak_xml_find (components, "component", &prev);
        }
    }
  return 0;
}

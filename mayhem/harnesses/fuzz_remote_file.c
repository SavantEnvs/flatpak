/* .flatpakrepo / .flatpakref keyfiles: the public flatpak_remote_new_from_file(name, GBytes) and
 * flatpak_parse_repofile (from_ref TRUE = .flatpakref, FALSE = .flatpakrepo): URL/collection-id
 * validation, base64 GPGKey decoding. First byte selects the entry point. */
#include "flatpak.h"
#include "flatpak-repo-utils-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (size < 1)
    return -1;
  uint8_t sel = data[0] % 3;
  data++, size--;
  g_autoptr(GError) error = NULL;

  if (sel == 0)
    {
      g_autoptr(GBytes) b = g_bytes_new (data, size);
      g_autoptr(FlatpakRemote) r = flatpak_remote_new_from_file ("fuzz", b, &error);
      if (r != NULL)
        {
          g_autofree char *url = flatpak_remote_get_url (r);
          g_autofree char *cid = flatpak_remote_get_collection_id (r);
          g_autofree char *title = flatpak_remote_get_title (r);
          g_autofree char *br = flatpak_remote_get_default_branch (r);
          g_autofree char *filt = flatpak_remote_get_filter (r);
        }
    }
  else
    {
      g_autofree char *s = fuzz_strndup (data, size);
      g_autoptr(GKeyFile) kf = g_key_file_new ();
      if (!g_key_file_load_from_data (kf, s, size, G_KEY_FILE_NONE, NULL))
        return 0;
      g_autoptr(GBytes) gpg = NULL;
      g_autoptr(GKeyFile) cfg = flatpak_parse_repofile ("fuzz", sel == 1, kf, &gpg, NULL, &error);
      if (cfg != NULL)
        {
          g_autofree char *txt = g_key_file_to_data (cfg, NULL, NULL);
        }
    }
  return 0;
}

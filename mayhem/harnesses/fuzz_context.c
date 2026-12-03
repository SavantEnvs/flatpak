/* App/runtime `metadata` keyfile permissions ([Context], [Session Bus Policy], [Environment], USB, ...)
 * via flatpak_context_load_metadata, then save_metadata (flatten on/off) + merge; plus the
 * --env-fd block parser (flatpak_context_parse_env_block) and USB rule/list parsers (flatpak-usb.c).
 * First byte selects the parser. */
#include "flatpak-context-private.h"
#include "flatpak-usb-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (size < 1)
    return -1;
  uint8_t sel = data[0] % 4;
  data++, size--;
  g_autoptr(GError) error = NULL;
  g_autofree char *s = fuzz_strndup (data, size);

  switch (sel)
    {
    case 0:
      {
        g_autoptr(GKeyFile) kf = g_key_file_new ();
        if (!g_key_file_load_from_data (kf, s, size, G_KEY_FILE_NONE, NULL))
          return 0;
        g_autoptr(FlatpakContext) ctx = flatpak_context_new ();
        if (!flatpak_context_load_metadata (ctx, kf, &error))
          return 0;
        g_autoptr(GKeyFile) out1 = g_key_file_new ();
        g_autoptr(GKeyFile) out2 = g_key_file_new ();
        flatpak_context_save_metadata (ctx, FALSE, out1);
        flatpak_context_save_metadata (ctx, TRUE, out2);
        g_autoptr(FlatpakContext) merged = flatpak_context_new ();
        flatpak_context_merge (merged, ctx);
        g_autoptr(GKeyFile) out3 = g_key_file_new ();
        flatpak_context_save_metadata (merged, FALSE, out3);
        g_autofree char *txt = g_key_file_to_data (out3, NULL, NULL);
        break;
      }
    case 1:
      {
        g_autoptr(FlatpakContext) ctx = flatpak_context_new ();
        (void) flatpak_context_parse_env_block (ctx, (const char *) data, size, &error);
        break;
      }
    case 2:
      {
        FlatpakUsbQuery *q = NULL;
        if (flatpak_usb_parse_usb (s, &q, &error))
          flatpak_usb_query_free (q);
        break;
      }
    default:
      {
        g_autoptr(FlatpakContext) ctx = flatpak_context_new ();
        if (flatpak_usb_parse_usb_list (s, ctx->enumerable_usb_devices, ctx->hidden_usb_devices, &error))
          {
            g_autofree char *a = flatpak_context_devices_to_usb_list (ctx->enumerable_usb_devices, FALSE);
            g_autofree char *b = flatpak_context_devices_to_usb_list (ctx->hidden_usb_devices, TRUE);
            g_autoptr(GPtrArray) args = g_ptr_array_new_with_free_func (g_free);
            flatpak_context_to_args (ctx, args);
          }
        break;
      }
    }
  return 0;
}

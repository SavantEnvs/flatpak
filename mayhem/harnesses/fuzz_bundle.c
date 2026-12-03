/* .flatpak single-file bundle through the public API flatpak_bundle_ref_new(GFile): flatpak_bundle_load
 * (ostree static-delta superblock GVariant, bundle metadata, appstream, icons, ref decompose). */
#include "flatpak.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  g_autofree char *path = fuzz_write_file ("input.flatpak", data, size);
  g_autoptr(GFile) file = g_file_new_for_path (path);
  g_autoptr(GError) error = NULL;
  g_autoptr(FlatpakBundleRef) ref = flatpak_bundle_ref_new (file, &error);
  if (ref != NULL)
    {
      g_autoptr(GBytes) md = flatpak_bundle_ref_get_metadata (ref);
      g_autoptr(GBytes) as = flatpak_bundle_ref_get_appstream (ref);
      g_autoptr(GBytes) icon = flatpak_bundle_ref_get_icon (ref, 64);
      g_autofree char *origin = flatpak_bundle_ref_get_origin (ref);
      g_autofree char *rt = flatpak_bundle_ref_get_runtime_repo_url (ref);
      g_autofree char *fmt = flatpak_ref_format_ref (FLATPAK_REF (ref));
      (void) flatpak_bundle_ref_get_installed_size (ref);
    }
  unlink (path);
  return 0;
}

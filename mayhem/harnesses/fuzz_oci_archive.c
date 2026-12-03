/* OCI image archive (tar of an OCI layout: oci-layout, index.json, blobs/sha256/...) through the public
 * libflatpak API flatpak_transaction_add_sideload_image_collection("oci-archive:<file>"): libarchive
 * unpack, index.json, manifest and image-config parsing in flatpak-image-collection.c /
 * flatpak-image-source.c / flatpak-oci-registry.c / flatpak-json-oci.c. */
#include "flatpak.h"
#include "fuzz_common.h"

static FlatpakInstallation *installation;

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (installation == NULL)
    {
      g_autofree char *p = g_build_filename (fuzz_scratch_dir (), "installation", NULL);
      g_autoptr(GFile) f = g_file_new_for_path (p);
      installation = flatpak_installation_new_for_path (f, TRUE, NULL, NULL);
      if (installation == NULL)
        abort ();
    }

  g_autofree char *path = fuzz_write_file ("image.tar", data, size);
  g_autofree char *location = g_strconcat ("oci-archive:", path, NULL);
  g_autoptr(GError) error = NULL;
  g_autoptr(FlatpakTransaction) t = flatpak_transaction_new_for_installation (installation, NULL, &error);
  if (t == NULL)
    abort ();
  (void) flatpak_transaction_add_sideload_image_collection (t, location, NULL, &error);
  unlink (path);
  return 0;
}

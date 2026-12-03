/* OCI JSON documents (manifest / index / image config / simple-signature) through flatpak's generic
 * JSON->struct demarshaller (flatpak-json.c) and the OCI types (flatpak-json-oci.c), then accessors and
 * flatpak_json_to_bytes re-serialization. First byte selects the document type. */
#include "flatpak-json-oci-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

static const char *media_types[] = {
  NULL,
  FLATPAK_OCI_MEDIA_TYPE_IMAGE_MANIFEST,
  FLATPAK_OCI_MEDIA_TYPE_IMAGE_INDEX,
  "application/vnd.docker.distribution.manifest.v2+json",
};

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (size < 1)
    return -1;
  uint8_t sel = data[0] % 6;
  g_autoptr(GBytes) bytes = g_bytes_new (data + 1, size - 1);
  g_autoptr(GError) error = NULL;

  if (sel < 4)
    {
      g_autoptr(FlatpakOciVersioned) v = flatpak_oci_versioned_from_json (bytes, media_types[sel], &error);
      if (v == NULL)
        return 0;
      (void) flatpak_oci_versioned_get_mediatype (v);
      (void) flatpak_oci_versioned_get_version (v);
      if (FLATPAK_IS_OCI_MANIFEST (v))
        {
          FlatpakOciManifest *m = FLATPAK_OCI_MANIFEST (v);
          int n = flatpak_oci_manifest_get_n_layers (m);
          for (int i = 0; i < n; i++)
            (void) flatpak_oci_manifest_get_layer_digest (m, i);
          (void) flatpak_oci_manifest_get_annotations (m);
          (void) flatpak_oci_manifest_find_delta_for (m, n > 0 ? flatpak_oci_manifest_get_layer_digest (m, 0) : "sha256:00",
                                                      "sha256:0000000000000000000000000000000000000000000000000000000000000000");
        }
      else if (FLATPAK_IS_OCI_INDEX (v))
        {
          FlatpakOciIndex *idx = FLATPAK_OCI_INDEX (v);
          (void) flatpak_oci_index_get_n_manifests (idx);
          (void) flatpak_oci_index_get_only_manifest (idx);
          (void) flatpak_oci_index_get_manifest (idx, "app/org.test.Hello/x86_64/master");
          (void) flatpak_oci_index_get_manifest_for_arch (idx, "amd64");
          (void) flatpak_oci_index_find_delta_for (idx, "sha256:0000000000000000000000000000000000000000000000000000000000000000");
        }
      g_autoptr(GBytes) out = flatpak_json_to_bytes (FLATPAK_JSON (v));
    }
  else if (sel == 4)
    {
      g_autoptr(FlatpakOciImage) img = flatpak_oci_image_from_json (bytes, &error);
      if (img == NULL)
        return 0;
      (void) flatpak_oci_image_get_n_layers (img);
      (void) flatpak_oci_image_get_labels (img);
      g_autoptr(GBytes) out = flatpak_json_to_bytes (FLATPAK_JSON (img));
    }
  else
    {
      g_autoptr(FlatpakJson) j = flatpak_json_from_bytes (bytes, FLATPAK_TYPE_OCI_SIGNATURE, &error);
      if (j == NULL)
        return 0;
      g_autoptr(GBytes) out = flatpak_json_to_bytes (j);
    }
  return 0;
}

/* Ref strings from remotes/users: the public flatpak_ref_parse, flatpak_decomposed_new_from_ref /
 * _from_refspec + accessors (flatpak-ref-utils.c), and flatpak_docker_reference_parse
 * (flatpak-docker-reference.c). */
#include "flatpak.h"
#include "flatpak-ref-utils-private.h"
#include "flatpak-docker-reference-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

static void
use_decomposed (FlatpakDecomposed *d)
{
  if (d == NULL)
    return;
  g_autofree char *id = flatpak_decomposed_dup_id (d);
  g_autofree char *arch = flatpak_decomposed_dup_arch (d);
  g_autofree char *branch = flatpak_decomposed_dup_branch (d);
  (void) flatpak_decomposed_id_is_subref (d);
}

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  g_autofree char *s = fuzz_strndup (data, size);
  g_autoptr(GError) e1 = NULL, e2 = NULL, e3 = NULL, e4 = NULL;

  g_autoptr(FlatpakRef) r = flatpak_ref_parse (s, &e1);
  if (r != NULL)
    {
      g_autofree char *f = flatpak_ref_format_ref (r);
    }
  g_autoptr(FlatpakDecomposed) d1 = flatpak_decomposed_new_from_ref (s, &e2);
  use_decomposed (d1);
  g_autoptr(FlatpakDecomposed) d2 = flatpak_decomposed_new_from_refspec (s, &e3);
  use_decomposed (d2);
  g_autoptr(FlatpakDockerReference) dr = flatpak_docker_reference_parse (s, &e4);
  if (dr != NULL)
    {
      (void) flatpak_docker_reference_get_uri (dr);
      (void) flatpak_docker_reference_get_repository (dr);
      (void) flatpak_docker_reference_get_tag (dr);
      (void) flatpak_docker_reference_get_digest (dr);
    }
  return 0;
}

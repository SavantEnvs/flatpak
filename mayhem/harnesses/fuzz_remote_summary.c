/* A remote's `summary` / `summary.idx` (GVariant, fetched over the network) through flatpak's own
 * readers: the generated VarSummary / VarSummaryIndex accessors, flatpak_summary_lookup_ref,
 * flatpak_summary_match_subrefs, flatpak_summary_find_ref_map and the FlatpakRemoteState lookups
 * (flatpak_remote_state_lookup_ref / _lookup_cache / _lookup_sparse_cache / _load_data /
 * _match_subrefs) that flatpak-dir.c runs on it.
 *
 * Input: 1 selector byte. Bit 0 set: the rest is a compat `summary`. Bit 0 clear: a 4-byte
 * little-endian length, the `summary.idx`, then the rest is the per-arch subsummary for x86_64.
 * Each blob is loaded the way flatpak-dir.c loads a fetched one
 * (summary_new_from_bytes_checked / summary_index_new_from_bytes_checked: untrusted
 * g_variant_new_from_bytes, rejected unless g_variant_is_normal_form) -- that check is flatpak's own,
 * reproduced here because those helpers are static. */
#include "flatpak-dir-private.h"
#include "flatpak-repo-utils-private.h"
#include "flatpak-variant-private.h"
#include "flatpak-variant-impl-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

static GVariant *
load_checked (const GVariantType *type, const uint8_t *data, size_t size)
{
  g_autoptr(GBytes) bytes = g_bytes_new (data, size);
  g_autoptr(GVariant) v = g_variant_ref_sink (g_variant_new_from_bytes (type, bytes, FALSE));
  if (!g_variant_is_normal_form (v))
    return NULL;
  return g_steal_pointer (&v);
}

/* Mirrors the static flatpak_remote_state_new () in flatpak-dir.c. */
static FlatpakRemoteState *
state_new (void)
{
  FlatpakRemoteState *state = g_new0 (FlatpakRemoteState, 1);
  state->refcount = 1;
  state->remote_name = g_strdup ("fuzz");
  state->sideload_repos = g_ptr_array_new_with_free_func (g_free);
  state->sideload_image_collections = g_ptr_array_new_with_free_func ((GDestroyNotify) g_object_unref);
  state->subsummaries = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, (GDestroyNotify) g_variant_unref);
  return state;
}

static void
query_ref (FlatpakRemoteState *state, GVariant *summary, const char *ref)
{
  g_autofree char *checksum = NULL;
  guint64 timestamp = 0, dl = 0, inst = 0;
  g_autoptr(GVariant) meta = NULL;
  g_autofree char *metadata = NULL;
  VarMetadataRef sparse;
  VarRefInfoRef info;

  (void) flatpak_remote_state_lookup_ref (state, ref, &checksum, &timestamp, &meta, NULL, NULL, NULL);
  (void) flatpak_remote_state_load_data (state, ref, &dl, &inst, &metadata, NULL);
  (void) flatpak_remote_state_lookup_sparse_cache (state, ref, &sparse, NULL);
  if (summary != NULL)
    {
      g_autofree char *c2 = NULL;
      (void) flatpak_summary_lookup_ref (summary, NULL, ref, &c2, &info);
      (void) flatpak_summary_lookup_ref (summary, "org.test.Collection", ref, NULL, NULL);
    }

  g_autoptr(FlatpakDecomposed) d = flatpak_decomposed_new_from_ref (ref, NULL);
  if (d != NULL)
    {
      g_autoptr(GPtrArray) subs = flatpak_remote_state_match_subrefs (state, d);
      if (summary != NULL)
        {
          g_autoptr(GPtrArray) subs2 = flatpak_summary_match_subrefs (summary, "org.test.Collection", d);
        }
    }
}

static void
walk_summary (FlatpakRemoteState *state, GVariant *summary)
{
  VarSummaryRef s = var_summary_from_gvariant (summary);
  VarRefMapRef map;
  gsize n;

  (void) var_metadata_lookup_uint32 (var_summary_get_metadata (s), "xa.summary-version", 0);
  (void) var_metadata_lookup_string (var_summary_get_metadata (s), "xa.title", NULL);
  if (!flatpak_summary_find_ref_map (s, NULL, &map))
    return;
  (void) flatpak_summary_find_ref_map (s, "org.test.Collection", NULL);

  query_ref (state, summary, "app/org.test.Hello/x86_64/master");
  query_ref (state, summary, "runtime/org.test.Platform/x86_64/master");

  n = var_ref_map_get_length (map);
  for (gsize i = 0; i < n && i < 16; i++)
    {
      VarRefMapEntryRef e = var_ref_map_get_at (map, i);
      const char *ref = var_ref_map_entry_get_ref (e);
      VarRefInfoRef info = var_ref_map_entry_get_info (e);
      gsize len;
      (void) var_ref_info_get_commit_size (info);
      (void) var_ref_info_peek_checksum (info, &len);
      (void) var_metadata_lookup_uint64 (var_ref_info_get_metadata (info), "ostree.commit.timestamp", 0);
      query_ref (state, summary, ref);
    }
}

static void
walk_index (GVariant *index)
{
  VarSummaryIndexRef idx = var_summary_index_from_gvariant (index);
  VarSummaryIndexSubsummariesRef subs = var_summary_index_get_subsummaries (idx);
  gsize n = var_summary_index_subsummaries_get_length (subs);
  VarSubsummaryRef found;

  (void) var_metadata_lookup_uint32 (var_summary_index_get_metadata (idx), "xa.cache-version", 0);
  (void) var_summary_index_subsummaries_lookup (subs, "x86_64", NULL, &found);
  for (gsize i = 0; i < n && i < 16; i++)
    {
      VarSummaryIndexSubsummariesEntryRef e = var_summary_index_subsummaries_get_at (subs, i);
      VarSubsummaryRef sub = var_summary_index_subsummaries_entry_get_value (e);
      gsize len;
      (void) var_summary_index_subsummaries_entry_get_key (e);
      (void) var_subsummary_peek_checksum (sub, &len);
      VarArrayofChecksumRef hist = var_subsummary_get_history (sub);
      (void) var_arrayof_checksum_get_length (hist);
      (void) var_metadata_lookup_string (var_subsummary_get_metadata (sub), "xa.title", NULL);
    }
}

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (size < 1)
    return -1;
  uint8_t sel = data[0];
  data += 1, size -= 1;

  FlatpakRemoteState *state = state_new ();
  g_autoptr(GVariant) summary = NULL;

  if ((sel & 1) == 1)
    {
      summary = load_checked (OSTREE_SUMMARY_GVARIANT_FORMAT, data, size);
      if (summary != NULL)
        {
          state->summary = g_variant_ref (summary);
          walk_summary (state, summary);
        }
    }
  else if (size >= 4)
    {
      size_t n = (size_t) data[0] | ((size_t) data[1] << 8) | ((size_t) data[2] << 16) | ((size_t) data[3] << 24);
      data += 4, size -= 4;
      if (n > size)
        n = size;
      g_autoptr(GVariant) index = load_checked (FLATPAK_SUMMARY_INDEX_GVARIANT_FORMAT, data, n);
      if (index != NULL)
        {
          walk_index (index);
          state->index = g_variant_ref (index);
          summary = load_checked (OSTREE_SUMMARY_GVARIANT_FORMAT, data + n, size - n);
          if (summary != NULL)
            g_hash_table_insert (state->subsummaries, g_strdup ("x86_64"), g_variant_ref (summary));
          if (summary != NULL)
            walk_summary (state, summary);
          else
            query_ref (state, NULL, "app/org.test.Hello/x86_64/master");
        }
    }

  flatpak_remote_state_unref (state);
  return 0;
}

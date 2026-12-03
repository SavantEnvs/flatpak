/* Remote summary-diff application, flatpak_summary_apply_diff(old, diff): the summary-diff format a
 * remote serves (flatpak-repo-utils.c). Input: 1 selector byte, a 4-byte little-endian length of the
 * old summary, the old summary, then the diff body.
 *
 * The diff a remote serves is gzip-compressed and flatpak_summary_apply_diff gunzips it first (CRC
 * checked), so almost any mutation of a compressed diff dies in the decompressor. With selector bit 0
 * clear the harness gzips the fuzzer's diff body itself (an uncompressed "xadf" header + ops + data),
 * so mutations reach the op parser; with it set the bytes go in raw, so the decompressor is fuzzed
 * too. */
#include "flatpak-repo-utils-private.h"
#include "fuzz_common.h"

int LLVMFuzzerTestOneInput (const uint8_t *data, size_t size);

static GBytes *
gzip_bytes (const uint8_t *data, size_t size)
{
  g_autoptr(GZlibCompressor) comp = g_zlib_compressor_new (G_ZLIB_COMPRESSOR_FORMAT_GZIP, -1);
  g_autoptr(GOutputStream) mem = g_memory_output_stream_new_resizable ();
  g_autoptr(GOutputStream) out = g_converter_output_stream_new (mem, G_CONVERTER (comp));
  if (!g_output_stream_write_all (out, data, size, NULL, NULL, NULL) ||
      !g_output_stream_close (out, NULL, NULL))
    abort ();
  return g_memory_output_stream_steal_as_bytes (G_MEMORY_OUTPUT_STREAM (mem));
}

int
LLVMFuzzerTestOneInput (const uint8_t *data, size_t size)
{
  if (size < 5)
    return -1;
  uint8_t sel = data[0];
  size_t n = (size_t) data[1] | ((size_t) data[2] << 8) | ((size_t) data[3] << 16) | ((size_t) data[4] << 24);
  data += 5, size -= 5;
  if (n > size)
    n = size;
  g_autoptr(GBytes) old = g_bytes_new (data, n);
  g_autoptr(GBytes) diff = (sel & 1) ? g_bytes_new (data + n, size - n) : gzip_bytes (data + n, size - n);
  g_autoptr(GError) error = NULL;
  g_autoptr(GBytes) res = flatpak_summary_apply_diff (old, diff, &error);
  return 0;
}

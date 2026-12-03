# syntax=docker/dockerfile:1.7
# Commit image for flatpak (libflatpak + common parsers), fuzzed with libFuzzer harnesses in mayhem/harnesses.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
      ca-certificates git meson ninja-build pkg-config bison gettext python3 python3-pyparsing \
      libcap-dev libarchive-dev libglib2.0-dev libcurl4-openssl-dev libxml2-dev libzstd-dev \
      libfuse3-dev fuse3 libostree-dev libjson-glib-dev libappstream-dev libgdk-pixbuf-2.0-dev \
      libseccomp-dev libgpgme-dev libxau-dev xdg-dbus-proxy bubblewrap libpolkit-gobject-1-dev \
      ostree polkitd socat dbus \
 && rm -rf /var/lib/apt/lists/*

# Meson wrap-git subprojects upstream fetches at configure time, pinned to the revisions in
# subprojects/*.wrap; build.sh copies them into subprojects/ (gitignored there) so configure runs offline.
ARG LIBGLNX_REV=2ed30d8a697edb914664ef53e0406fc651a4a611
ARG VSC_REV=4c18b9ef404bb97ba4cfd1312f9de7cffea62334
RUN set -e; \
    fetch() { d="$1"; url="$2"; rev="$3"; mkdir -p "$d/src"; git -C "$d/src" init -q; \
      git -C "$d/src" fetch -q --depth 1 "$url" "$rev"; git -C "$d/src" checkout -q FETCH_HEAD; \
      test "$(git -C "$d/src" rev-parse HEAD)" = "$rev"; rm -rf "$d/src/.git"; chmod -R a+rX "$d"; }; \
    fetch /opt/toolchains/deps/libglnx-${LIBGLNX_REV} https://gitlab.gnome.org/GNOME/libglnx.git ${LIBGLNX_REV}; \
    fetch /opt/toolchains/deps/variant-schema-compiler-${VSC_REV} https://gitlab.gnome.org/alexl/variant-schema-compiler.git ${VSC_REV}
ENV FLATPAK_LIBGLNX_SRC=/opt/toolchains/deps/libglnx-2ed30d8a697edb914664ef53e0406fc651a4a611/src \
    FLATPAK_VSC_SRC=/opt/toolchains/deps/variant-schema-compiler-4c18b9ef404bb97ba4cfd1312f9de7cffea62334/src

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi
RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem

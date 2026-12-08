/* Copyright (C) 2026 OnionHEN / LightningMods
 *
 * Seqlock record published by the daemon FPS sampler and read by ShellUI.
 * Header-only: ShellUI must not link libonion_fps (no DMAP / ioctl).
 */
#pragma once

#include <onion/system_tmp.h>

#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ONION_FPS_MAGIC 0x4F465053u /* 'OFPS' */
#define ONION_FPS_SAMPLE_BYTES 128
#define ONION_FPS_STALE_NS 3000000000ull /* 3 s */

enum OnionFpsSource {
  ONION_FPS_SRC_NONE = 0,
  ONION_FPS_SRC_SCANOUT = 1u << 0,
  ONION_FPS_SRC_RING = 1u << 1,
  ONION_FPS_SRC_GLOBAL = 1u << 2,
  ONION_FPS_SRC_HYBRID = 1u << 3,
  ONION_FPS_SRC_MULTIPASS = 1u << 4,
  ONION_FPS_SRC_BC = 1u << 5,
  ONION_FPS_SRC_ETAHEN = 1u << 6
};

enum OnionFpsReadStatus {
  ONION_FPS_READ_OK = 0,
  ONION_FPS_READ_BAD_ARGUMENT = -1,
  ONION_FPS_READ_OPEN_FAILED = -2,
  ONION_FPS_READ_STAT_FAILED = -3,
  ONION_FPS_READ_TOO_SMALL = -4,
  ONION_FPS_READ_MAP_FAILED = -5,
  ONION_FPS_READ_SEQLOCK_FAILED = -6,
  ONION_FPS_READ_BAD_MAGIC = -7,
  ONION_FPS_READ_INVALID = -8,
  ONION_FPS_READ_STALE = -9
};

struct OnionFpsSample {
  uint32_t magic;
  uint32_t seq;
  int32_t pid;
  uint8_t valid;
  uint8_t source;
  uint8_t pad[2];
  float fps;
  uint32_t pad_align;
  uint64_t unix_ns;
  char title_id[16];
  uint8_t reserved[80];
};

static inline uint64_t onion_fps_realtime_ns(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    return 0;
  return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static inline int onion_fps_seqlock_load(const volatile struct OnionFpsSample *src,
                                         struct OnionFpsSample *dst) {
  if (!src || !dst)
    return -1;
  for (int i = 0; i < 8; ++i) {
    const uint32_t s1 = __atomic_load_n(&src->seq, __ATOMIC_ACQUIRE);
    if (s1 & 1u)
      continue;
    memcpy(dst, (const void *)src, sizeof(*dst));
    const uint32_t s2 = __atomic_load_n(&src->seq, __ATOMIC_ACQUIRE);
    if (s1 == s2 && (s2 & 1u) == 0)
      return 0;
  }
  return -1;
}

static inline int onion_fps_read_path(const char *path,
                                      struct OnionFpsSample *out) {
  if (!path || !out)
    return ONION_FPS_READ_BAD_ARGUMENT;
  memset(out, 0, sizeof(*out));
  const int fd = open(path, O_RDONLY);
  if (fd < 0)
    return ONION_FPS_READ_OPEN_FAILED;
  struct stat st;
  if (fstat(fd, &st) != 0) {
    close(fd);
    return ONION_FPS_READ_STAT_FAILED;
  }
  if (st.st_size < ONION_FPS_SAMPLE_BYTES) {
    close(fd);
    return ONION_FPS_READ_TOO_SMALL;
  }
  void *p = mmap(NULL, ONION_FPS_SAMPLE_BYTES, PROT_READ, MAP_SHARED, fd, 0);
  close(fd);
  if (p == MAP_FAILED)
    return ONION_FPS_READ_MAP_FAILED;

  struct OnionFpsSample local;
  const int load_status =
      onion_fps_seqlock_load((const volatile struct OnionFpsSample *)p,
                             &local);
  munmap(p, ONION_FPS_SAMPLE_BYTES);
  if (load_status != 0)
    return ONION_FPS_READ_SEQLOCK_FAILED;
  if (local.magic != ONION_FPS_MAGIC)
    return ONION_FPS_READ_BAD_MAGIC;
  if (!local.valid)
    return ONION_FPS_READ_INVALID;
  const uint64_t now = onion_fps_realtime_ns();
  if (local.unix_ns == 0 || now < local.unix_ns ||
      now - local.unix_ns > ONION_FPS_STALE_NS)
    return ONION_FPS_READ_STALE;
  *out = local;
  return ONION_FPS_READ_OK;
}

static inline int onion_fps_read(struct OnionFpsSample *out) {
  return onion_fps_read_path(ONION_SYSTEM_TMP_FPS_SAMPLE, out);
}

static inline int etahen_fps_read(struct OnionFpsSample *out) {
  return onion_fps_read_path(ETA_SYSTEM_TMP_FPS_SAMPLE, out);
}

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
static_assert(sizeof(OnionFpsSample) == ONION_FPS_SAMPLE_BYTES,
              "OnionFpsSample must stay 128 bytes");
static_assert(offsetof(OnionFpsSample, unix_ns) == 24,
              "unix_ns must be 8-byte aligned");
#endif

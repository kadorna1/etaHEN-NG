/* Copyright (C) 2025 OnionHEN / LightningMods
 * Adapted for etaHEN-NG by kadorna1.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 3, or (at your option) any later
 * version.
 */

#include "settings_bundle_patch.h"

#include <stdint.h>
#include <string.h>

namespace {

constexpr unsigned char kHermesMagic[] = {0xc6, 0x1f, 0xbc, 0x03,
                                          0xc1, 0x03, 0x19, 0x1f};
constexpr size_t kHbcSourceHashOffset = 0x0c;
constexpr size_t kHbcFileLengthOffset = 0x20;
constexpr size_t kHbcFooterSha1Size = 20;
constexpr size_t kMaxHermesHeaderScan = 0x2000;

struct SettingsBundleFingerprint {
  const char *name;
  uint32_t file_length;
  uint8_t source_hash[20];
};

// Fingerprints are copied from OnionHEN-NG's firmware-aware NPXS40008
// Settings bundle policy. They prevent edits to unrelated Hermes bundles.
constexpr SettingsBundleFingerprint kSettingsProfiles[] = {
    {"11.00", 0x4fa540,
     {0x18, 0x24, 0xc9, 0xfb, 0x56, 0x2e, 0x31, 0xee, 0xf6, 0x51,
      0xbb, 0x38, 0x74, 0xc1, 0xc7, 0x3f, 0x7f, 0x6e, 0x24, 0xb0}},
    {"11.20", 0x4f45b8,
     {0xd0, 0x34, 0x62, 0xa9, 0x12, 0xc4, 0xb5, 0xb8, 0xdb, 0x4a,
      0x98, 0xd0, 0x44, 0xb9, 0xd4, 0x88, 0xa2, 0xdf, 0xfc, 0x7a}},
    {"11.40", 0x4f45c4,
     {0xa7, 0xb7, 0x31, 0x57, 0x1f, 0x84, 0xb6, 0xcd, 0xaf, 0x7c,
      0x42, 0x27, 0xa9, 0x80, 0xba, 0x5e, 0xe2, 0x00, 0x04, 0xa8}},
    {"11.60", 0x4f4bfc,
     {0x92, 0x56, 0x61, 0x24, 0xb6, 0xcf, 0xe0, 0xb0, 0xa7, 0xc8,
      0x12, 0xfc, 0x8a, 0x3b, 0xbf, 0xcf, 0x32, 0xac, 0x46, 0x83}},
    {"12.00/12.02", 0x4e7bec,
     {0xfc, 0x7c, 0x4f, 0x15, 0xaf, 0x42, 0x92, 0x9e, 0x1d, 0x52,
      0x42, 0x0c, 0x2d, 0x17, 0x49, 0x44, 0xb4, 0xa8, 0x80, 0x43}},
    {"12.60", 0x4e9028,
     {0x75, 0x74, 0x7b, 0xb5, 0xfa, 0x7e, 0x3a, 0x4e, 0x22, 0xd5,
      0x57, 0x88, 0x2f, 0x52, 0x81, 0xe4, 0xd1, 0xf1, 0x29, 0x59}},
    {"12.70", 0x4e9048,
     {0x44, 0x5d, 0xa8, 0xbc, 0xba, 0x93, 0xda, 0x16, 0x54, 0x73,
      0xd3, 0xda, 0x49, 0x1d, 0x9b, 0x13, 0xf9, 0x63, 0x16, 0xcd}},
    {"12.40/12.20", 0x4e8e54,
     {0x5d, 0x44, 0x61, 0x85, 0x8b, 0x0a, 0x38, 0xfc, 0x6e, 0x7b,
      0x08, 0x6d, 0xbf, 0xda, 0xb6, 0x19, 0x51, 0x59, 0x08, 0x0e}},
    {"13.00", 0x4eb9b4,
     {0x5f, 0xb0, 0x07, 0xc0, 0x0f, 0x7b, 0xa3, 0x45, 0x41, 0x03,
      0x2b, 0x29, 0x97, 0xbd, 0xab, 0xd1, 0x9d, 0x53, 0x4e, 0x78}},
    {"13.20/13.40/13.42", 0x4ebe08,
     {0xfb, 0x05, 0x75, 0x14, 0x64, 0x29, 0x17, 0x61, 0xde, 0x1f,
      0xdc, 0xd9, 0x57, 0x6f, 0xc2, 0x6a, 0x02, 0x93, 0x0e, 0x10}},
    {"13.60", 0x4ebc8c,
     {0xa4, 0x00, 0xa5, 0xca, 0x93, 0x2e, 0xfc, 0x80, 0xcb, 0x65,
      0x12, 0x61, 0x09, 0x03, 0x10, 0x0f, 0xa0, 0x3a, 0x87, 0x17}},
};

constexpr unsigned char kOldLabel[] = {
    0x05, 0x26, 'D', 0x00, 'e', 0x00, 'b', 0x00, 'u', 0x00,
    'g',  0x00, ' ', 0x00, 'S', 0x00, 'e', 0x00, 't', 0x00,
    't',  0x00, 'i', 0x00, 'n', 0x00, 'g', 0x00, 's', 0x00,
};

// The Hermes menu title has a fixed 15-code-unit slot. Use the closest
// equal-length etaHEN-NG label there; the Toolbox XML itself carries the full
// “etaHEN-NG Toolbox” title after the route opens.
constexpr unsigned char kEtaHENLabel[] = {
    'e', 0x00, 't', 0x00, 'a', 0x00, 'H', 0x00, 'E', 0x00,
    'N', 0x00, '-', 0x00, 'N', 0x00, 'G', 0x00, ' ', 0x00,
    'T', 0x00, 'o', 0x00, 'o', 0x00, 'l', 0x00, 's', 0x00,
};

static_assert(sizeof(kOldLabel) == sizeof(kEtaHENLabel));

struct HbcView {
  unsigned char *data;
  size_t size;
};

uint32_t read_u32le(const unsigned char *data) {
  return static_cast<uint32_t>(data[0]) |
         (static_cast<uint32_t>(data[1]) << 8) |
         (static_cast<uint32_t>(data[2]) << 16) |
         (static_cast<uint32_t>(data[3]) << 24);
}

bool contains(const HbcView &hbc, const void *needle, size_t needle_size) {
  if (!needle || needle_size == 0 || needle_size > hbc.size) {
    return false;
  }
  const auto *bytes = static_cast<const unsigned char *>(needle);
  for (size_t offset = 0; offset + needle_size <= hbc.size; ++offset) {
    if (memcmp(hbc.data + offset, bytes, needle_size) == 0) {
      return true;
    }
  }
  return false;
}

bool locate_hermes_payload(unsigned char *buffer, size_t size,
                           HbcView *hbc) {
  const size_t scan_size = size < kMaxHermesHeaderScan
                               ? size
                               : kMaxHermesHeaderScan;
  for (size_t offset = 0;
       offset + sizeof(kHermesMagic) <= scan_size; ++offset) {
    if (memcmp(buffer + offset, kHermesMagic, sizeof(kHermesMagic)) == 0) {
      *hbc = {buffer + offset, size - offset};
      return true;
    }
  }
  return false;
}

const SettingsBundleFingerprint *find_profile(uint32_t file_length,
                                              const uint8_t *source_hash) {
  for (const SettingsBundleFingerprint &profile : kSettingsProfiles) {
    if (profile.file_length == file_length &&
        memcmp(profile.source_hash, source_hash, sizeof(profile.source_hash)) == 0) {
      return &profile;
    }
  }
  return nullptr;
}

int replace_first(HbcView hbc, const unsigned char *needle,
                  const unsigned char *replacement, size_t length) {
  for (size_t offset = 0; offset + length <= hbc.size; ++offset) {
    if (memcmp(hbc.data + offset, needle, length) == 0) {
      memcpy(hbc.data + offset, replacement, length);
      return 1;
    }
  }
  return 0;
}

uint32_t rotate_left(uint32_t value, unsigned amount) {
  return (value << amount) | (value >> (32 - amount));
}

uint32_t read_u32be(const unsigned char *data) {
  return (static_cast<uint32_t>(data[0]) << 24) |
         (static_cast<uint32_t>(data[1]) << 16) |
         (static_cast<uint32_t>(data[2]) << 8) |
         static_cast<uint32_t>(data[3]);
}

void sha1_transform(uint32_t state[5], const unsigned char block[64]) {
  uint32_t words[80];
  for (unsigned i = 0; i < 16; ++i)
    words[i] = read_u32be(block + i * 4);
  for (unsigned i = 16; i < 80; ++i)
    words[i] = rotate_left(words[i - 3] ^ words[i - 8] ^ words[i - 14] ^
                               words[i - 16],
                           1);

  uint32_t a = state[0];
  uint32_t b = state[1];
  uint32_t c = state[2];
  uint32_t d = state[3];
  uint32_t e = state[4];
  for (unsigned i = 0; i < 80; ++i) {
    uint32_t f;
    uint32_t k;
    if (i < 20) {
      f = (b & c) | ((~b) & d);
      k = 0x5a827999u;
    } else if (i < 40) {
      f = b ^ c ^ d;
      k = 0x6ed9eba1u;
    } else if (i < 60) {
      f = (b & c) | (b & d) | (c & d);
      k = 0x8f1bbcdcu;
    } else {
      f = b ^ c ^ d;
      k = 0xca62c1d6u;
    }
    const uint32_t temp = rotate_left(a, 5) + f + e + k + words[i];
    e = d;
    d = c;
    c = rotate_left(b, 30);
    b = a;
    a = temp;
  }
  state[0] += a;
  state[1] += b;
  state[2] += c;
  state[3] += d;
  state[4] += e;
}

void sha1_digest(const unsigned char *data, size_t length,
                 unsigned char digest[kHbcFooterSha1Size]) {
  uint32_t state[5] = {0x67452301u, 0xefcdab89u, 0x98badcfeu,
                       0x10325476u, 0xc3d2e1f0u};
  size_t offset = 0;
  while (length - offset >= 64) {
    sha1_transform(state, data + offset);
    offset += 64;
  }

  unsigned char tail[128] = {};
  const size_t remaining = length - offset;
  if (remaining)
    memcpy(tail, data + offset, remaining);
  tail[remaining] = 0x80;
  const size_t padded_size = remaining < 56 ? 64 : 128;
  const uint64_t bit_length = static_cast<uint64_t>(length) * 8;
  for (unsigned i = 0; i < 8; ++i)
    tail[padded_size - 1 - i] =
        static_cast<unsigned char>(bit_length >> (i * 8));
  sha1_transform(state, tail);
  if (padded_size == 128)
    sha1_transform(state, tail + 64);

  for (unsigned i = 0; i < 5; ++i) {
    digest[i * 4] = static_cast<unsigned char>(state[i] >> 24);
    digest[i * 4 + 1] = static_cast<unsigned char>(state[i] >> 16);
    digest[i * 4 + 2] = static_cast<unsigned char>(state[i] >> 8);
    digest[i * 4 + 3] = static_cast<unsigned char>(state[i]);
  }
}

void update_footer_sha1(const HbcView &hbc, size_t file_length) {
  const size_t footer_offset = file_length - kHbcFooterSha1Size;
  unsigned char digest[kHbcFooterSha1Size];
  sha1_digest(hbc.data, footer_offset, digest);
  memcpy(hbc.data + footer_offset, digest, sizeof(digest));
}

} // namespace

SettingsBundleLabelPatchResult patch_settings_bundle_label(
    unsigned char *buffer, size_t size, const char **profile_name) {
  if (profile_name) {
    *profile_name = nullptr;
  }
  if (!buffer || size < kHbcFileLengthOffset + sizeof(uint32_t)) {
    return SettingsBundleLabelPatchResult::NotRecognized;
  }

  HbcView hbc = {};
  if (!locate_hermes_payload(buffer, size, &hbc) ||
      hbc.size < kHbcFileLengthOffset + sizeof(uint32_t)) {
    return SettingsBundleLabelPatchResult::NotRecognized;
  }

  const uint32_t file_length = read_u32le(hbc.data + kHbcFileLengthOffset);
  if (file_length < kHbcFooterSha1Size || file_length > hbc.size) {
    return SettingsBundleLabelPatchResult::NotRecognized;
  }

  const SettingsBundleFingerprint *profile = find_profile(
      file_length, hbc.data + kHbcSourceHashOffset);
  if (!profile) {
    return SettingsBundleLabelPatchResult::NotRecognized;
  }
  if (profile_name) {
    *profile_name = profile->name;
  }

  hbc.size = file_length;
  static constexpr char kSettingsUri[] = "pssettings:play";
  static constexpr char kDebugSettingsFunction[] = "debug_settings";
  if (!contains(hbc, kSettingsUri, sizeof(kSettingsUri) - 1) ||
      !contains(hbc, kDebugSettingsFunction,
                sizeof(kDebugSettingsFunction) - 1)) {
    return SettingsBundleLabelPatchResult::RecognizedLabelMissing;
  }

  if (replace_first(hbc, kOldLabel, kEtaHENLabel, sizeof(kOldLabel))) {
    update_footer_sha1(hbc, file_length);
    return SettingsBundleLabelPatchResult::Patched;
  }
  if (contains(hbc, kEtaHENLabel, sizeof(kEtaHENLabel))) {
    return SettingsBundleLabelPatchResult::AlreadyPatched;
  }
  return SettingsBundleLabelPatchResult::RecognizedLabelMissing;
}

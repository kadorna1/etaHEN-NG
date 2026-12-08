#pragma once

#include <stddef.h>

enum class SettingsBundleLabelPatchResult {
  NotRecognized,
  Patched,
  AlreadyPatched,
  RecognizedLabelMissing,
};

SettingsBundleLabelPatchResult patch_settings_bundle_label(
    unsigned char *buffer, size_t size, const char **profile_name);

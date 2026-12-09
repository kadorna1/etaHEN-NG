/* Copyright (C) 2026 OnionHEN / LightningMods
 * etaHEN integration for the OnionHEN skip-hook FPS sampler.
 */
#include "globalconf.hpp"

#include <onion/fps_agc.hpp>
#include <onion/fps_bc.hpp>
#include <onion/fps_dce.hpp>
#include <onion/fps_formula.hpp>
#include <onion/fps_publish.hpp>
#include <onion/log.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <pthread.h>
#include <string>
#include <time.h>
#include <unistd.h>

extern bool Get_Running_App_TID(std::string &title_id, int &big_app_id);
extern int get_game_pid();
extern "C" int sceKernelGetProcessName(int pid, char *name);

namespace {

constexpr const char *kOnionStyleMarker = "/system_tmp/onionhen_fps_enabled";
constexpr const char *kEtaStyleMarker = "/system_tmp/fps_enabled";
constexpr unsigned kWindowSize = onion::fps::kWindow;

struct CounterState {
  uint64_t count = 0;
  double time_sec = 0.0;
  bool have = false;
};

double monotonic_seconds() {
  struct timespec ts {};
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
    return 0.0;
  return static_cast<double>(ts.tv_sec) +
         static_cast<double>(ts.tv_nsec) / 1000000000.0;
}

bool sample_rate(CounterState &state, uint64_t count, float *rate) {
  if (!rate)
    return false;
  const double now = monotonic_seconds();
  if (now <= 0.0)
    return false;
  if (!state.have) {
    state.count = count;
    state.time_sec = now;
    state.have = true;
    return false;
  }
  if (now <= state.time_sec || count <= state.count) {
    state.count = count;
    state.time_sec = now;
    return false;
  }
  const double hz = onion::fps::hz_from_delta(count - state.count,
                                               now - state.time_sec);
  state.count = count;
  state.time_sec = now;
  if (hz <= 0.0)
    return false;
  *rate = static_cast<float>(hz);
  return true;
}

void publish_invalid(int pid = -1, const char *title_id = nullptr) {
  OnionFpsSample sample {};
  sample.pid = pid;
  sample.valid = 0;
  sample.unix_ns = onion_fps_realtime_ns();
  if (title_id)
    std::strncpy(sample.title_id, title_id, sizeof(sample.title_id) - 1);
  onion::fps::publish(sample);
}

struct SamplerState {
  onion::fps::DceSource dce;
  onion::fps::AgcSources agc;
  onion::fps::BcGnmHook bc_hook;
  CounterState scanout;
  CounterState ring;
  CounterState global;
  CounterState bc;
  float window[kWindowSize] {};
  unsigned window_count = 0;
  unsigned window_index = 0;
  pid_t pid = -1;
  std::string title_id;
  double next_bc_install = 0.0;

  void reset_target(pid_t new_pid, const std::string &new_title_id) {
    dce.close();
    agc.reset();
    bc_hook.reset();
    scanout = {};
    ring = {};
    global = {};
    bc = {};
    window_count = 0;
    window_index = 0;
    next_bc_install = 0.0;
    pid = new_pid;
    title_id = new_title_id;
  }

  float smooth(float value) {
    window[window_index] = value;
    window_index = (window_index + 1) % kWindowSize;
    if (window_count < kWindowSize)
      ++window_count;
    return onion::fps::rolling_mean(window, static_cast<int>(window_count));
  }
};

void publish_value(SamplerState &state, const std::string &title_id,
                   uint8_t source, float fps) {
  OnionFpsSample sample {};
  sample.pid = static_cast<int>(state.pid);
  sample.valid = 1;
  sample.source = source;
  sample.fps = state.smooth(fps);
  sample.unix_ns = onion_fps_realtime_ns();
  std::strncpy(sample.title_id, title_id.c_str(), sizeof(sample.title_id) - 1);
  onion::fps::publish(sample);
}

void sample_bc(SamplerState &state, const std::string &title_id) {
  const double now = monotonic_seconds();
  if (!state.bc_hook.installed() && now >= state.next_bc_install) {
    state.next_bc_install = now + 0.5;
    const auto status = state.bc_hook.install(state.pid);
    LOG_INFO("PS4 FPS hook install tid=%s pid=%d status=%s",
             title_id.c_str(), static_cast<int>(state.pid),
             onion::fps::bc_hook_status_name(status));
  }

  uint64_t count = 0;
  float fps = 0.0f;
  onion::fps::BcHookStatus status = onion::fps::BcHookStatus::NotAttempted;
  if (state.bc_hook.installed() && state.bc_hook.sample(&count, &status) &&
      sample_rate(state.bc, count, &fps) && fps >= onion::fps::kFpsMin &&
      fps <= onion::fps::kFpsMax) {
    publish_value(state, title_id, ONION_FPS_SRC_BC, fps);
  } else {
    static double last_invalid_log = 0.0;
    const double now = monotonic_seconds();
    if (now - last_invalid_log >= 5.0) {
      LOG_WARN("FPS sampler has no valid PS4 BC sample tid=%s pid=%d hook_installed=%d status=%s count=%llu",
               title_id.c_str(), static_cast<int>(state.pid),
               state.bc_hook.installed() ? 1 : 0,
               onion::fps::bc_hook_status_name(status),
               static_cast<unsigned long long>(count));
      last_invalid_log = now;
    }
    publish_invalid(static_cast<int>(state.pid), title_id.c_str());
  }
}

void sample_native(SamplerState &state, const std::string &title_id) {
  onion::fps::HybridIn input;
  uint64_t ring_count = 0;
  uint64_t global_count = 0;
  uint64_t scanout_count = 0;
  float ring_fps = 0.0f;
  float global_fps = 0.0f;
  float scanout_fps = 0.0f;
  onion::fps::AgcSampleStatus ring_status =
      onion::fps::AgcSampleStatus::NotAttempted;
  onion::fps::AgcSampleStatus global_status =
      onion::fps::AgcSampleStatus::NotAttempted;
  onion::fps::DceSampleStatus dce_status =
      onion::fps::DceSampleStatus::NotAttempted;

  const bool ring_read =
      state.agc.sample_ring(state.pid, &ring_count, &ring_status);
  const bool ring_rate =
      ring_read && sample_rate(state.ring, ring_count, &ring_fps);
  if (ring_rate) {
    input.ring_ok = true;
    input.ring = ring_fps;
  }
  const bool global_read =
      state.agc.sample_global(state.pid, &global_count, &global_status);
  const bool global_rate =
      global_read && sample_rate(state.global, global_count, &global_fps);
  if (global_rate) {
    input.global_ok = true;
    input.global = global_fps;
  }
  const bool scanout_read = state.dce.sample(&scanout_count, &dce_status);
  const bool scanout_rate =
      scanout_read && sample_rate(state.scanout, scanout_count, &scanout_fps);
  if (scanout_rate) {
    input.scanout_ok = true;
    input.scanout = scanout_fps;
  }

  onion::fps::HybridOut output = onion::fps::compose(input);
  const bool render_live = input.ring_ok || input.global_ok;
  if (input.scanout_ok && (!render_live || !output.valid)) {
    output.valid = true;
    output.fps = input.scanout;
    output.source = ONION_FPS_SRC_SCANOUT;
  }
  if (output.valid)
    publish_value(state, title_id, output.source, output.fps);
  else {
    static double last_invalid_log = 0.0;
    const double now = monotonic_seconds();
    if (now - last_invalid_log >= 5.0) {
      LOG_WARN("FPS sampler has no valid native sample tid=%s pid=%d ring=%d global=%d scanout=%d dce_open=%d dce_unavailable=%d errno=%d",
               title_id.c_str(), static_cast<int>(state.pid),
               input.ring_ok ? 1 : 0, input.global_ok ? 1 : 0,
               input.scanout_ok ? 1 : 0, state.dce.is_open() ? 1 : 0,
               state.dce.unavailable() ? 1 : 0, state.dce.last_errno());
      LOG_WARN("FPS sampler native status tid=%s ring=%s global=%s dce=%s",
               title_id.c_str(),
               onion::fps::agc_sample_status_name(ring_status),
               onion::fps::agc_sample_status_name(global_status),
               onion::fps::dce_sample_status_name(dce_status));
      LOG_WARN("FPS sampler native counts tid=%s ring=%llu/%d/%.2f global=%llu/%d/%.2f scanout=%llu/%d/%.2f",
               title_id.c_str(),
               static_cast<unsigned long long>(ring_count), ring_rate ? 1 : 0,
               ring_fps,
               static_cast<unsigned long long>(global_count), global_rate ? 1 : 0,
               global_fps,
               static_cast<unsigned long long>(scanout_count),
               scanout_rate ? 1 : 0, scanout_fps);
      last_invalid_log = now;
    }
    publish_invalid(static_cast<int>(state.pid), title_id.c_str());
  }
}

void *fps_sampler_thread(void *) {
  const bool sample_file_ready = onion::fps::publish_open();
  LOG_INFO("FPS sampler started sample_file=%s ready=%d eta_marker=%s onion_marker=%s",
           ONION_SYSTEM_TMP_FPS_SAMPLE, sample_file_ready ? 1 : 0,
           kEtaStyleMarker, kOnionStyleMarker);
  SamplerState state;
  bool has_enabled_state = false;
  bool previous_eta_enabled = false;
  bool previous_onion_enabled = false;
  double last_target_log = 0.0;

  for (;;) {
    const bool eta_style_enabled = access(kEtaStyleMarker, F_OK) == 0;
    const bool onion_style_enabled = access(kOnionStyleMarker, F_OK) == 0;
    const bool enabled = eta_style_enabled || onion_style_enabled;
    if (!has_enabled_state || eta_style_enabled != previous_eta_enabled ||
        onion_style_enabled != previous_onion_enabled) {
      LOG_INFO("FPS sampler styles etaHEN=%d OnionHEN=%d",
               eta_style_enabled ? 1 : 0, onion_style_enabled ? 1 : 0);
      has_enabled_state = true;
      previous_eta_enabled = eta_style_enabled;
      previous_onion_enabled = onion_style_enabled;
    }
    if (!enabled) {
      /* Keep a live BC hook's state so re-enabling does not patch it twice. */
      publish_invalid();
      usleep(250000);
      continue;
    }

    std::string title_id;
    int big_app_id = 0;
    if (!Get_Running_App_TID(title_id, big_app_id)) {
      const double now = monotonic_seconds();
      if (now - last_target_log >= 5.0) {
        LOG_INFO("FPS sampler waiting for a running game");
        last_target_log = now;
      }
      publish_invalid();
      usleep(250000);
      continue;
    }

    const int pid = get_game_pid();
    if (pid <= 0) {
      const double now = monotonic_seconds();
      if (now - last_target_log >= 5.0) {
        LOG_WARN("FPS sampler found title=%s app_id=%d but no game pid",
                 title_id.c_str(), big_app_id);
        last_target_log = now;
      }
      publish_invalid();
      usleep(250000);
      continue;
    }
    if (pid != state.pid || title_id != state.title_id) {
      state.reset_target(pid, title_id);
      LOG_INFO("FPS sampler target tid=%s app_id=%d pid=%d type=%s",
               title_id.c_str(), big_app_id, pid,
               onion::fps::is_ps4_bc_title(title_id.c_str())
                   ? "PS4 BC"
                   : (onion::fps::is_ps5_native_title(title_id.c_str())
                          ? "PS5 native"
                          : "unsupported"));
    }

    if (onion::fps::is_ps4_bc_title(title_id.c_str())) {
      /* etaHEN's injected flip hook remains the PS4 BC source in etaHEN
       * style. Do not install a second BC hook; the native sampler is needed
       * as a fallback only for PS5-native titles. */
      if (onion_style_enabled)
        sample_bc(state, title_id);
      else
        publish_invalid(static_cast<int>(state.pid), title_id.c_str());
    }
    else if (onion::fps::is_ps5_native_title(title_id.c_str()))
      sample_native(state, title_id);
    else
      publish_invalid(pid, title_id.c_str());

    usleep(33000);
  }
  return nullptr;
}

} // namespace

void start_onion_fps_sampler() {
  static std::atomic_bool started{false};
  bool expected = false;
  if (!started.compare_exchange_strong(expected, true))
    return;

  pthread_t thread{};
  if (pthread_create(&thread, nullptr, fps_sampler_thread, nullptr) == 0)
    pthread_detach(thread);
  else
    started.store(false);
}

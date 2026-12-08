#pragma once

#include <stdio.h>

/* Keep sampler diagnostics in the same stream that klogsrv captures. */
void etaHEN_log(const char *fmt, ...);

#define LOG_TRACE(...) etaHEN_log("[fps trace] " __VA_ARGS__)
#define LOG_DEBUG(...) etaHEN_log("[fps debug] " __VA_ARGS__)
#define LOG_INFO(...)  etaHEN_log("[fps info] " __VA_ARGS__)
#define LOG_WARN(...)  etaHEN_log("[fps warn] " __VA_ARGS__)
#define LOG_ERROR(...) etaHEN_log("[fps error] " __VA_ARGS__)

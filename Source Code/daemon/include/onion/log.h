#pragma once

#include <stdio.h>

/* Adapt OnionHEN's logging calls to etaHEN's daemon log stream. */
#define LOG_TRACE(...) do { printf("[fps trace] "); printf(__VA_ARGS__); printf("\n"); } while (0)
#define LOG_DEBUG(...) do { printf("[fps debug] "); printf(__VA_ARGS__); printf("\n"); } while (0)
#define LOG_INFO(...)  do { printf("[fps info] ");  printf(__VA_ARGS__); printf("\n"); } while (0)
#define LOG_WARN(...)  do { printf("[fps warn] ");  printf(__VA_ARGS__); printf("\n"); } while (0)
#define LOG_ERROR(...) do { printf("[fps error] "); printf(__VA_ARGS__); printf("\n"); } while (0)

#!/usr/bin/env python3
"""Fail CI if etaHEN's runtime firmware gate drifts from its offset tables."""

from __future__ import annotations

import re
import sys
from pathlib import Path


def fail(message: str) -> None:
    raise SystemExit(f"firmware-profile check failed: {message}")


def read(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8")
    except OSError as exc:
        fail(f"cannot read {path}: {exc}")


def braced_body(source: str, marker: str, label: str) -> str:
    start = source.find(marker)
    if start < 0:
        fail(f"missing {label} declaration ({marker})")
    brace = source.find("{", start)
    if brace < 0:
        fail(f"missing body for {label}")
    depth = 0
    for pos in range(brace, len(source)):
        char = source[pos]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1 : pos]
    fail(f"unterminated body for {label}")


def case_set(body: str, pattern: str) -> set[int]:
    return {int(match, 16) for match in re.findall(pattern, body)}


def main() -> None:
    root = Path(__file__).resolve().parents[1]
    eta_root = root / "Source Code"
    kstuff_root = root / "kstuff-ng"

    offsets = read(eta_root / "libhijacker/source/offsets.cpp")
    bootstrap = read(eta_root / "bootstrapper/source/main.cpp")
    util_main = read(eta_root / "util/source/main.cpp")
    daemon_main = read(eta_root / "daemon/source/main.cpp")
    kstuff_offsets = read(kstuff_root / "src/core/offsets.c")
    kstuff_main = read(kstuff_root / "src/main.c")
    kstuff_fpkg_manager = read(kstuff_root / "src/fpkg/fpkg_manager.c")
    kstuff_table = kstuff_root / "src/core/offsets/13_60.h"

    constants = {
        name: int(value, 16)
        for name, value in re.findall(
            r"static constexpr uint32_t\s+(V[A-Z0-9]+)\s*=\s*(0x[0-9a-fA-F]+)\s*;",
            offsets,
        )
    }
    if "V1360" not in constants or constants["V1360"] != 0x13600000:
        fail("V1360 must be defined as 0x13600000")
    if "const uint32_t fw_code = sys_ver.version >> 16;" not in bootstrap:
        fail("bootstrapper does not normalize the detected firmware code")
    if "r0gdb_get_fw_version() >> 16" not in kstuff_main:
        fail("kstuff does not normalize its independently detected firmware code")

    table_names = (
        "allproc",
        "security_flags",
        "qa_flags",
        "utoken_flags",
        "root_vnode",
    )
    expected_14xx = {
        "allproc": "allprocOffset = 0x28D9EA0;",
        "security_flags": "return 0x0DA4064;",
        "qa_flags": "return 0x0DA4064 + 0x24;",
        "utoken_flags": "return 0x0DA4064 + 0x8C;",
        "root_vnode": "return 0x315B510;",
    }
    table_sets: dict[str, set[int]] = {}
    for name in table_names:
        body = braced_body(offsets, f"size_t {name}()", name)
        labels = re.findall(r"case\s+(V[A-Z0-9]+)\s*:", body)
        unknown = sorted(set(labels) - constants.keys())
        if unknown:
            fail(f"{name} references undefined firmware constants: {unknown}")
        table_sets[name] = {constants[label] >> 16 for label in labels}
        if not table_sets[name]:
            fail(f"{name} has no firmware cases")
        shared_14xx = re.search(
            r"case V1400:.*?case V1442:\s*" + re.escape(expected_14xx[name]),
            body,
            re.DOTALL,
        )
        if not shared_14xx:
            fail(f"{name} does not use the pinned SDK 14.xx offset family")

    reference = table_sets["allproc"]
    for name, profiles in table_sets.items():
        if profiles != reference:
            missing = sorted(reference - profiles)
            extra = sorted(profiles - reference)
            fail(
                f"{name} firmware set differs from allproc "
                f"(missing={missing}, extra={extra})"
            )

    gate_body = braced_body(
        bootstrap, "static bool is_supported_etaHEN_firmware", "etaHEN firmware gate"
    )
    gate = case_set(gate_body, r"case\s+(0x[0-9a-fA-F]+)\s*:")
    if gate != reference:
        missing = sorted(reference - gate)
        extra = sorted(gate - reference)
        fail(f"bootstrapper allowlist differs from offset tables "
             f"(missing={missing}, extra={extra})")

    dispatch_body = braced_body(kstuff_offsets, "int set_offsets(void)", "kstuff offset dispatcher")
    kstuff_profiles = case_set(dispatch_body, r"case\s+(0x[0-9a-fA-F]+)\s*:")
    missing_from_kstuff = sorted(gate - kstuff_profiles)
    if missing_from_kstuff:
        fail(f"kstuff lacks firmware dispatch cases: {missing_from_kstuff}")
    if not kstuff_table.is_file():
        fail("kstuff 13.60 offset table is missing")
    if '#include "offsets/13_60.h"' not in kstuff_offsets:
        fail("kstuff dispatcher does not include the 13.60 table")
    if 0x1360 not in gate or 0x1360 not in kstuff_profiles:
        fail("13.60 is not present in both etaHEN and kstuff dispatchers")
    for code in (0x1400, 0x1410, 0x1420, 0x1422, 0x1423, 0x1440, 0x1442):
        table = kstuff_root / f"src/core/offsets/{code >> 8:02x}_{code & 0xff:02x}.h"
        if code not in gate or code not in kstuff_profiles:
            fail(f"14.xx firmware {code:04x} missing from etaHEN or kstuff")
        if not table.is_file() or f'#include "offsets/{table.name}"' not in kstuff_offsets:
            fail(f"kstuff offset table for {code:04x} is missing")

    eta_status = re.search(
        r'#define\s+ETAHEN_KSTUFF_STATUS_PATH\s+"([^"]+)"', bootstrap
    )
    kstuff_status = re.search(
        r'#define\s+ETAHEN_KSTUFF_STATUS_PATH\s+"([^"]+)"', kstuff_main
    )
    if not eta_status or not kstuff_status or eta_status.group(1) != kstuff_status.group(1):
        fail("etaHEN and kstuff status-file paths do not match")
    if 'sscanf(status, "%31s %x %ld"' not in bootstrap:
        fail("etaHEN status parser does not validate state, firmware and PID")
    if 'kill((pid_t)status_pid, 0) == 0' not in bootstrap:
        fail("etaHEN does not require the reported kstuff process to remain alive")
    if 'sceKernelMprotect(probe, sizeof(probe), 0x7) == 0' not in bootstrap:
        fail("etaHEN does not verify kstuff's mprotect capability")
    if 'snprintf(status, sizeof(status), "%s 0x%04x %ld\\n"' not in kstuff_main:
        fail("kstuff status writer does not emit firmware, PID and a newline")
    if 'write_startup_status("READY"' not in kstuff_main:
        fail("kstuff does not emit a READY state")
    if '"FPKG_READY"' not in kstuff_main or \
            'etahen_report_fpkg_status(1)' not in kstuff_fpkg_manager or \
            'etahen_report_fpkg_status(0)' not in kstuff_fpkg_manager:
        fail("kstuff does not report initial FPKG validation")
    if 'strcmp(state, "FPKG_READY") == 0' not in bootstrap:
        fail("etaHEN does not parse kstuff FPKG readiness")
    if ('fw_code >= 0x1400' not in bootstrap or
            'kstuff_14xx_start, kstuff_14xx_size' not in bootstrap or
            'kstuff_legacy_start, kstuff_legacy_size' not in bootstrap):
        fail("etaHEN does not select the matching embedded kstuff-ng build")
    send_kstuff = 'if (!send_embedded_elf_to_elfldr("kstuff-ng", kstuff.address, kstuff.size))'
    send_util = 'if (!send_embedded_elf_to_elfldr("etaHEN utility", util_start, util_size))'
    wait_util = 'pid = wait_for_process("etaHEN Utility")'
    send_daemon = 'if (!send_embedded_elf_to_elfldr("etaHEN daemon", daemon_start, daemon_size))'
    wait_daemon = 'pid = wait_for_process("etaHEN Daemon")'
    for marker, description in (
        (send_kstuff, "embedded kstuff"),
        (send_util, "utility daemon"),
        (send_daemon, "main daemon"),
    ):
        if marker not in bootstrap:
            fail(f"etaHEN does not send the {description} through elfldr:9021")
    if wait_util not in bootstrap or wait_daemon not in bootstrap:
        fail("etaHEN does not wait for the first-hop-launched service processes")
    if 'sceKernelSetProcessName("etaHEN Utility")' not in util_main:
        fail("utility daemon does not name itself for first-hop process discovery")
    if 'sceKernelSetProcessName("etaHEN Daemon")' not in daemon_main:
        fail("main daemon does not name itself for first-hop process discovery")
    if "if (!wait_for_embedded_kstuff(fw_code, false))" not in bootstrap:
        fail("etaHEN does not fail closed when kstuff core readiness fails")
    if "if (fw_code >= 0x0300 && !wait_for_embedded_kstuff(fw_code, true))" not in bootstrap:
        fail("etaHEN autoload does not wait for kstuff FPKG readiness")
    if "if (unlink(ETAHEN_KSTUFF_STATUS_PATH) < 0 && errno != ENOENT)" not in bootstrap:
        fail("etaHEN does not fail closed when stale status cannot be removed")
    if 'mkdir("/data/etaHEN", 0777);' not in bootstrap:
        fail("bootstrapper does not create the status-file parent directory")
    if "htons(9021)" not in bootstrap or "INADDR_LOOPBACK" not in bootstrap:
        fail("etaHEN does not target the local first-hop elfldr listener")
    readiness_wait = bootstrap.find("if (!wait_for_embedded_kstuff(fw_code, false))")
    fpkg_wait = bootstrap.find(
        "if (fw_code >= 0x0300 && !wait_for_embedded_kstuff(fw_code, true))"
    )
    autoload_scan = bootstrap.find("char **plugin_paths = find_plugin_files()")
    send_pos = bootstrap.find(send_kstuff)
    send_util_pos = bootstrap.find(send_util)
    wait_util_pos = bootstrap.find(wait_util)
    send_daemon_pos = bootstrap.find(send_daemon)
    wait_daemon_pos = bootstrap.find(wait_daemon)
    utility_start = bootstrap.find('klog_printf("Starting Utility etaHEN services')
    daemon_start = bootstrap.find('klog_printf("Starting the main etaHEN daemon')
    if (send_pos < 0 or readiness_wait < send_pos or utility_start < 0 or
            readiness_wait > utility_start or send_util_pos < utility_start or
            wait_util_pos < send_util_pos or send_daemon_pos < wait_util_pos or
            daemon_start < 0 or send_daemon_pos < daemon_start or
            wait_daemon_pos < send_daemon_pos):
        fail("etaHEN services are launched before kstuff readiness is verified")
    if fpkg_wait < wait_daemon_pos or autoload_scan < fpkg_wait:
        fail("etaHEN autoload starts before kstuff FPKG readiness is verified")
    core_init = kstuff_main.find("int rv = core_main(")
    ready_write = kstuff_main.find('write_startup_status("READY"')
    core_error = kstuff_main.find('write_startup_status("ERROR_CORE_INITIALIZATION"')
    if core_init < 0 or ready_write < core_init or core_error < core_init:
        fail("kstuff READY/error status is not gated on core_main initialization")

    print(
        "Firmware profiles OK: "
        f"{len(reference)} etaHEN profiles match all five offset tables; "
        f"kstuff contains {len(kstuff_profiles)} dispatch cases; "
        "13.60, first-hop startup, and FPKG-ready autoload checks verified."
    )


if __name__ == "__main__":
    main()

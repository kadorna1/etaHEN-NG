#!/usr/bin/env python3
"""Add etaHEN's PID-bound core and FPKG readiness handshake to kstuff-ng."""

from __future__ import annotations

import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "kstuff-ng" / "src" / "main.c"
STATUS_PATH = "/data/etaHEN/kstuff.status"

INCLUDES = '''#include <fcntl.h>
#include <stdio.h>
#include "core/r0gdb.h"
'''

HELPER = f'''#define ETAHEN_KSTUFF_STATUS_PATH "{STATUS_PATH}"

static uint32_t etahen_fw_code;

static void write_startup_status(const char *state, uint32_t fw_code)
{{
    char status[96];
    int length = snprintf(status, sizeof(status), "%s 0x%04x %ld\\n",
                          state, fw_code, (long)getpid());
    if(length <= 0 || (size_t)length >= sizeof(status))
        return;

    int fd = open(ETAHEN_KSTUFF_STATUS_PATH,
                  O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if(fd < 0)
    {{
        klog_printf("kstuff-ng: unable to publish startup status (%d)\\n", fd);
        return;
    }}

    ssize_t written = write(fd, status, (size_t)length);
    close(fd);
    if(written != length)
        klog_printf("kstuff-ng: incomplete startup status write\\n");
}}

void etahen_report_fpkg_status(int success)
{{
    const char *state = success ? "FPKG_READY" : "ERROR_FPKG_INITIALIZATION";
    write_startup_status(state, etahen_fw_code);
    klog_printf("kstuff-ng: etaHEN startup status %s\\n", state);
}}
'''


def replace_once(source: str, old: str, new: str, label: str) -> str:
    count = source.count(old)
    if count != 1:
        raise SystemExit(f"kstuff-ng layout changed: expected one {label}, found {count}")
    return source.replace(old, new, 1)


def patch_readiness_handshake() -> None:
    source = MAIN.read_text(encoding="utf-8")
    if 'write_startup_status("READY"' in source:
        if 'etahen_report_fpkg_status' not in source:
            raise SystemExit("old etaHEN readiness patch present; use a clean upstream checkout")
        print("etaHEN readiness handshake already present")
        return

    source = replace_once(
        source,
        '#include <ps5/klog.h>\n',
        '#include <ps5/klog.h>\n' + INCLUDES,
        "klog include",
    )
    source = replace_once(
        source,
        "int sceKernelSetProcessName(const char *name);\n",
        "int sceKernelSetProcessName(const char *name);\n\n" + HELPER,
        "process-name declaration",
    )
    source = replace_once(
        source,
        '    sceKernelSetProcessName("kstuff.elf");\n',
        '    sceKernelSetProcessName("kstuff.elf");\n'
        '    uint32_t fw_code = r0gdb_get_fw_version() >> 16;\n'
        '    etahen_fw_code = fw_code;\n'
        '    write_startup_status("STARTING", fw_code);\n',
        "main entry",
    )
    source = replace_once(
        source,
        '        klog_printf("kstuff-ng: no payload args\\n");\n'
        '        return 1;\n',
        '        klog_printf("kstuff-ng: no payload args\\n");\n'
        '        write_startup_status("ERROR_NO_PAYLOAD_ARGS", fw_code);\n'
        '        return 1;\n',
        "missing-arguments failure",
    )
    source = replace_once(
        source,
        '        if(fpkg_resume_gate_rv)\n'
        '            return 1;\n',
        '        if(fpkg_resume_gate_rv)\n'
        '        {\n'
        '            write_startup_status("ERROR_RESUME_GATE", fw_code);\n'
        '            return 1;\n'
        '        }\n',
        "resume-gate failure",
    )
    source = replace_once(
        source,
        '    if(rv != 0)\n'
        '        return rv;\n',
        '    if(rv != 0)\n'
        '    {\n'
        '        write_startup_status("ERROR_CORE_INITIALIZATION", fw_code);\n'
        '        return rv;\n'
        '    }\n',
        "core initialization failure",
    )
    source = replace_once(
        source,
        '        klog_printf("kstuff-ng: core/hook initialization failed; power monitor not started\\n");\n'
        '        return 1;\n',
        '        klog_printf("kstuff-ng: core/hook initialization failed; power monitor not started\\n");\n'
        '        write_startup_status("ERROR_CORE_HOOK_INITIALIZATION", fw_code);\n'
        '        return 1;\n',
        "core-hook failure",
    )
    source = replace_once(
        source,
        '    if(fpkg_monitor_rv)\n',
        '    if(!fpkg_supported)\n'
        '        etahen_report_fpkg_status(1);\n\n'
        '    if(fpkg_monitor_rv)\n',
        "FPKG-unsupported readiness point",
    )
    source = replace_once(
        source,
        '    if(args->payloadout && *args->payloadout == 0)\n',
        '    write_startup_status("READY", fw_code);\n\n'
        '    if(args->payloadout && *args->payloadout == 0)\n',
        "ready publication point",
    )
    MAIN.write_text(source, encoding="utf-8")
    print("Applied etaHEN core and FPKG readiness handshake to upstream kstuff-ng")


def patch_makefile() -> None:
    path = ROOT / "kstuff-ng" / "Makefile"
    source = path.read_text(encoding="utf-8")
    original = source
    homebrew = "PS5_HOMEBREW := $(PS5_PAYLOAD_SDK)/target/user/homebrew"
    if homebrew not in source:
        source = replace_once(
            source,
            "KSTUFF_OBS ?= 0\n",
            "KSTUFF_OBS ?= 0\n" + homebrew + "\n",
            "KSTUFF_OBS setting",
        )

    match = re.search(r"^CPPFLAGS \+= .*?$", source, re.MULTILINE)
    if not match:
        raise SystemExit("kstuff-ng Makefile layout changed: missing CPPFLAGS")
    cppflags = match.group(0)
    if "-I$(PS5_HOMEBREW)/include" not in cppflags:
        cppflags = cppflags.replace("CPPFLAGS += ", "CPPFLAGS += -I$(PS5_HOMEBREW)/include ", 1)
    if "-DPS5KEK" not in cppflags:
        cppflags += " -DPS5KEK"
    source = source[:match.start()] + cppflags + source[match.end():]

    if "-L$(PS5_HOMEBREW)/lib" not in source:
        match = re.search(r"^CPPFLAGS \+= .*?$", source, re.MULTILINE)
        if not match:
            raise SystemExit("kstuff-ng Makefile layout changed: missing CPPFLAGS insertion point")
        source = source[:match.end()] + "\nLDFLAGS += -L$(PS5_HOMEBREW)/lib" + source[match.end():]

    lines = source.splitlines(keepends=True)
    link_index = next(
        (i for i, line in enumerate(lines) if line.startswith("\t$(CC)") and "-o $@" in line),
        None,
    )
    if link_index is None:
        raise SystemExit("kstuff-ng Makefile layout changed: missing kstuff link command")
    if "$(LDFLAGS)" not in lines[link_index] and "-L$(PS5_HOMEBREW)/lib" not in lines[link_index]:
        lines[link_index] = lines[link_index].replace("\t$(CC)", "\t$(CC) $(LDFLAGS)", 1)
    source = "".join(lines)
    if source != original:
        path.write_text(source, encoding="utf-8")


def patch_security_flag_helpers() -> None:
    path = ROOT / "kstuff-ng" / "src" / "fpkg" / "fpkg_manager.c"
    source = path.read_text(encoding="utf-8")
    include_anchor = "#include <ps5/kernel.h>"
    if include_anchor not in source:
        raise SystemExit("kstuff-ng fpkg manager layout changed: missing kernel.h include")
    if "#include <ps5/iommu.h>" not in source:
        source = source.replace(include_anchor, include_anchor + "\n#include <ps5/iommu.h>", 1)

    marker = "static int restore_sleep_security_flag(struct power_monitor_state *monitor)"
    if "static int kstuff_get_secflags(" not in source:
        helpers = """/* Use the SDK IOMMU copy helper for security flags on firmware 7.00+. */
static int kstuff_get_secflags(uint32_t *flags)
{
    if(!flags || !KERNEL_ADDRESS_SECURITY_FLAGS)
        return -1;
    return kernel_copyout(KERNEL_ADDRESS_SECURITY_FLAGS, flags, sizeof(*flags));
}

static int kstuff_set_secflags(uint32_t flags)
{
    if(!KERNEL_ADDRESS_SECURITY_FLAGS)
        return -1;
    if(kernel_get_fw_version() < 0x7000000)
        return kernel_copyin(&flags, KERNEL_ADDRESS_SECURITY_FLAGS, sizeof(flags));
    return kernel_iommu_copyin(&flags, KERNEL_ADDRESS_SECURITY_FLAGS, sizeof(flags));
}

"""
        source = replace_once(source, marker, helpers + marker, "resume helper")
    else:
        start = source.find("static int kstuff_get_secflags(")
        end = source.find(marker, start)
        if end < 0:
            raise SystemExit("kstuff-ng fpkg manager layout changed: malformed security-flag helpers")
        helpers = """static int kstuff_get_secflags(uint32_t *flags)
{
    if(!flags || !KERNEL_ADDRESS_SECURITY_FLAGS)
        return -1;
    return kernel_copyout(KERNEL_ADDRESS_SECURITY_FLAGS, flags, sizeof(*flags));
}

static int kstuff_set_secflags(uint32_t flags)
{
    if(!KERNEL_ADDRESS_SECURITY_FLAGS)
        return -1;
    if(kernel_get_fw_version() < 0x7000000)
        return kernel_copyin(&flags, KERNEL_ADDRESS_SECURITY_FLAGS, sizeof(flags));
    return kernel_iommu_copyin(&flags, KERNEL_ADDRESS_SECURITY_FLAGS, sizeof(flags));
}

"""
        source = source[:start] + helpers + source[end:]

    source = source.replace("kernel_get_secflags(", "kstuff_get_secflags(")
    source = source.replace("kernel_set_secflags(", "kstuff_set_secflags(")
    path.write_text(source, encoding="utf-8")


def patch_fpkg_ready_signal() -> None:
    path = ROOT / "kstuff-ng" / "src" / "fpkg" / "fpkg_manager.c"
    source = path.read_text(encoding="utf-8")
    if "etahen_report_fpkg_status" in source:
        print("etaHEN FPKG readiness signal already present")
        return
    source = replace_once(
        source,
        '#include "../../include/fpkg-firmware-profile.h"\n',
        '#include "../../include/fpkg-firmware-profile.h"\n\n'
        'extern void etahen_report_fpkg_status(int success);\n'
        'static int etahen_initial_fpkg_reported;\n',
        "FPKG readiness declaration",
    )
    source = replace_once(
        source,
        '                    complete_resume_gate_request(monitor, 1);\n'
        '                }\n'
        '                else if(result < 0)\n',
        '                    complete_resume_gate_request(monitor, 1);\n'
        '                    if(!etahen_initial_fpkg_reported)\n'
        '                    {\n'
        '                        etahen_initial_fpkg_reported = 1;\n'
        '                        etahen_report_fpkg_status(1);\n'
        '                    }\n'
        '                }\n'
        '                else if(result < 0)\n',
        "initial FPKG success",
    )
    source = replace_once(
        source,
        '                    complete_resume_gate_request(monitor, monitor->no_retained_mounts);\n'
        '                }\n'
        '            }\n'
        '        }\n'
        '        usleep(POWER_POLL_INTERVAL_US);\n',
        '                    complete_resume_gate_request(monitor, monitor->no_retained_mounts);\n'
        '                    if(!etahen_initial_fpkg_reported)\n'
        '                    {\n'
        '                        etahen_initial_fpkg_reported = 1;\n'
        '                        etahen_report_fpkg_status(0);\n'
        '                    }\n'
        '                }\n'
        '            }\n'
        '        }\n'
        '        usleep(POWER_POLL_INTERVAL_US);\n',
        "initial FPKG failure",
    )
    path.write_text(source, encoding="utf-8")


def main() -> None:
    patch_readiness_handshake()
    patch_makefile()
    patch_security_flag_helpers()
    patch_fpkg_ready_signal()


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Add etaHEN's PID-bound readiness handshake to upstream kstuff-ng."""

from __future__ import annotations

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = ROOT / "kstuff-ng" / "src" / "main.c"
STATUS_PATH = "/data/etaHEN/kstuff.status"

INCLUDES = '''#include <fcntl.h>
#include <stdio.h>
#include "core/r0gdb.h"
'''

HELPER = f'''#define ETAHEN_KSTUFF_STATUS_PATH "{STATUS_PATH}"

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
'''


def replace_once(source: str, old: str, new: str, label: str) -> str:
    count = source.count(old)
    if count != 1:
        raise SystemExit(f"kstuff-ng layout changed: expected one {label}, found {count}")
    return source.replace(old, new, 1)


def main() -> None:
    source = MAIN.read_text(encoding="utf-8")
    if 'write_startup_status("READY"' in source:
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
        '    if(args->payloadout && *args->payloadout == 0)\n',
        '    write_startup_status("READY", fw_code);\n\n'
        '    if(args->payloadout && *args->payloadout == 0)\n',
        "ready publication point",
    )
    MAIN.write_text(source, encoding="utf-8")
    print("Applied etaHEN PID-bound readiness handshake to upstream kstuff-ng")


if __name__ == "__main__":
    main()

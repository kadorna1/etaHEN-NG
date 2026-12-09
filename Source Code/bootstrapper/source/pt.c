/* Copyright (C) 2024 John Törnblom

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.  */

#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

#include <sys/ptrace.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/user.h>

#include <ps5/kernel.h>
#include <ps5/klog.h>

#include "pt.h"


static int
sys_ptrace(int request, pid_t pid, caddr_t addr, int data) {
  uint8_t privcaps[16] = {0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,
                          0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
  pid_t mypid = getpid();
  uint8_t caps[16];
  uint64_t authid;
  int ret;
  int syscall_errno = 0;

  if(!(authid=kernel_get_ucred_authid(mypid))) {
    klog_printf("sys_ptrace: get authid failed (request=%d pid=%d errno=%d)\n",
                request, pid, errno);
    return -1;
  }
  if(kernel_get_ucred_caps(mypid, caps)) {
    klog_printf("sys_ptrace: get caps failed (request=%d pid=%d errno=%d)\n",
                request, pid, errno);
    return -1;
  }

  if(kernel_set_ucred_authid(mypid, 0x4800000000010003l)) {
    klog_printf("sys_ptrace: set authid failed (request=%d pid=%d errno=%d)\n",
                request, pid, errno);
    return -1;
  }
  if(kernel_set_ucred_caps(mypid, privcaps)) {
    klog_printf("sys_ptrace: set caps failed (request=%d pid=%d errno=%d)\n",
                request, pid, errno);
    return -1;
  }

  ret = (int)syscall(SYS_ptrace, request, pid, addr, data);
  if(ret == -1) {
    syscall_errno = errno;
  }

  if(kernel_set_ucred_authid(mypid, authid)) {
    klog_printf("sys_ptrace: restore authid failed (request=%d pid=%d ptrace_rc=%d errno=%d)\n",
                request, pid, ret, errno);
    return -1;
  }
  if(kernel_set_ucred_caps(mypid, caps)) {
    klog_printf("sys_ptrace: restore caps failed (request=%d pid=%d ptrace_rc=%d errno=%d)\n",
                request, pid, ret, errno);
    return -1;
  }
  if(ret == -1) {
    klog_printf("sys_ptrace: request failed (request=%d pid=%d addr=%p data=%d errno=%d)\n",
                request, pid, addr, data, syscall_errno);
  }

  return ret;
}


intptr_t
pt_resolve(pid_t pid, const char* nid) {
  intptr_t addr;
  unsigned int libkernel_handle = 0;
  unsigned int libkernel_sys_handle = 0;
  unsigned int libkernel_web_handle = 0;
  unsigned int target_eboot_handle = 0;
  unsigned int self_libkernel_handle = 0;
  int libkernel_rc;
  int libkernel_sys_rc;
  int libkernel_web_rc;
  int target_eboot_rc;
  int self_libkernel_rc;
  int libkernel_errno = 0;
  int libkernel_sys_errno = 0;
  int libkernel_web_errno = 0;
  int target_eboot_errno = 0;
  int self_libkernel_errno = 0;

  if((addr=kernel_dynlib_resolve(pid, 0x1, nid))) {
    return addr;
  }
  if((addr=kernel_dynlib_resolve(pid, 0x2001, nid))) {
    return addr;
  }

  libkernel_rc = kernel_dynlib_handle(pid, "libkernel.sprx", &libkernel_handle);
  if(libkernel_rc) {
    libkernel_errno = errno;
  } else if(libkernel_handle != 0x1 &&
            (addr=kernel_dynlib_resolve(pid, libkernel_handle, nid))) {
    return addr;
  }

  libkernel_sys_rc = kernel_dynlib_handle(pid, "libkernel_sys.sprx",
                                           &libkernel_sys_handle);
  if(libkernel_sys_rc) {
    libkernel_sys_errno = errno;
  } else if(libkernel_sys_handle != 0x2001 &&
            (addr=kernel_dynlib_resolve(pid, libkernel_sys_handle, nid))) {
    return addr;
  }

  libkernel_web_rc = kernel_dynlib_handle(pid, "libkernel_web.sprx",
                                           &libkernel_web_handle);
  if(libkernel_web_rc) {
    libkernel_web_errno = errno;
  } else if(libkernel_web_handle != 0x1 &&
            libkernel_web_handle != 0x2001 &&
            (addr=kernel_dynlib_resolve(pid, libkernel_web_handle, nid))) {
    return addr;
  }

  if(strcmp(nid, "HoLVWNanBBc") == 0) {
    target_eboot_rc = kernel_dynlib_handle(pid, "eboot.bin",
                                           &target_eboot_handle);
    if(target_eboot_rc) {
      target_eboot_errno = errno;
    }
    self_libkernel_rc = kernel_dynlib_handle(-1, "libkernel.sprx",
                                             &self_libkernel_handle);
    if(self_libkernel_rc) {
      self_libkernel_errno = errno;
    }

    klog_printf("pt_resolve: syscall NID unresolved (pid=%d libkernel_rc=%d handle=0x%x errno=%d libkernel_sys_rc=%d handle=0x%x errno=%d libkernel_web_rc=%d handle=0x%x errno=%d target_eboot_rc=%d handle=0x%x errno=%d self_libkernel_rc=%d handle=0x%x errno=%d)\n",
                pid, libkernel_rc, libkernel_handle, libkernel_errno,
                libkernel_sys_rc, libkernel_sys_handle, libkernel_sys_errno,
                libkernel_web_rc, libkernel_web_handle, libkernel_web_errno,
                target_eboot_rc, target_eboot_handle, target_eboot_errno,
                self_libkernel_rc, self_libkernel_handle, self_libkernel_errno);
  }

  return 0;
}


int
pt_trace_me(void) {
  return sys_ptrace(PT_TRACE_ME, 0, 0, 0);
}


int
pt_attach(pid_t pid) {
  if(sys_ptrace(PT_ATTACH, pid, 0, 0) == -1) {
    return -1;
  }

  if(waitpid(pid, 0, 0) == -1) {
    return -1;
  }

  return 0;
}


int
pt_detach(pid_t pid, int sig) {
  if(sys_ptrace(PT_DETACH, pid, 0, sig) == -1) {
    return -1;
  }

  return 0;
}

int
pt_follow_fork(pid_t pid) {
  if(sys_ptrace(PT_FOLLOW_FORK, pid, NULL, 1) == -1) {
    return -1;
  }

  if(sys_ptrace(PT_LWP_EVENTS, pid, NULL, 1) == -1) {
    return -1;
  }

  return 0;
}


int
pt_follow_exec(pid_t pid) {
  if(sys_ptrace(PT_LWP_EVENTS, pid, NULL, 1) == -1) {
    return -1;
  }

  return 0;
}


pid_t
pt_await_child(pid_t pid) {
  struct ptrace_lwpinfo lwpinfo;

  memset(&lwpinfo, 0, sizeof(lwpinfo));
  while(!(lwpinfo.pl_flags & PL_FLAG_FORKED)) {
    if(waitpid(pid, NULL, 0) == -1) {
      return -1;
    }

    if(sys_ptrace(PT_LWPINFO, pid, (caddr_t)&lwpinfo, sizeof(lwpinfo)) == -1) {
      return -1;
    }
  }

  if(waitpid(lwpinfo.pl_child_pid, NULL, 0) == -1) {
    return -1;
  }

  return lwpinfo.pl_child_pid;
}


int
pt_await_exec(pid_t pid) {
  struct ptrace_lwpinfo lwpinfo;

  memset(&lwpinfo, 0, sizeof(lwpinfo));
  while(!(lwpinfo.pl_flags & PL_FLAG_EXEC)) {
    if(waitpid(pid, NULL, 0) == -1) {
      return -1;
    }

    if(sys_ptrace(PT_LWPINFO, pid, (caddr_t)&lwpinfo, sizeof(lwpinfo)) == -1) {
      return -1;
    }
  }

  return 0;
}


int
pt_step(int pid) {
  int rc;
  int status = 0;
  pid_t waited;

  if((rc = sys_ptrace(PT_STEP, pid, (caddr_t)1, 0))) {
    klog_printf("pt_step: PT_STEP failed (pid=%d rc=%d errno=%d)\n", pid, rc, errno);
    return -1;
  }

  waited = waitpid(pid, &status, 0);
  if(waited < 0) {
    klog_printf("pt_step: waitpid failed (pid=%d errno=%d)\n", pid, errno);
    return -1;
  }
  if(!WIFSTOPPED(status)) {
    klog_printf("pt_step: child did not stop after PT_STEP (pid=%d waited=%d status=0x%x exited=%d exit_status=%d signaled=%d signal=%d)\n",
                pid, waited, status, WIFEXITED(status),
                WIFEXITED(status) ? WEXITSTATUS(status) : -1,
                WIFSIGNALED(status),
                WIFSIGNALED(status) ? WTERMSIG(status) : -1);
    return -1;
  }

  return 0;
}


int
pt_continue(pid_t pid, int sig) {
  if(sys_ptrace(PT_CONTINUE, pid, (caddr_t)1, sig) == -1) {
    return -1;
  }

  return 0;
}


int
pt_getint(pid_t pid, intptr_t addr) {
  return sys_ptrace(PT_READ_D, pid, (caddr_t)addr, 0);
}


int
pt_getregs(pid_t pid, struct reg *r) {
  return sys_ptrace(PT_GETREGS, pid, (caddr_t)r, 0);
}


int
pt_setregs(pid_t pid, const struct reg *r) {
  return sys_ptrace(PT_SETREGS, pid, (caddr_t)r, 0);
}


static int
pt_getfpregs(pid_t pid, struct fpreg *r) {
  return sys_ptrace(PT_GETFPREGS, pid, (caddr_t)r, 0);
}


static int
pt_setfpregs(pid_t pid, const struct fpreg *r) {
  return sys_ptrace(PT_SETFPREGS, pid, (caddr_t)r, 0);
}


/*
 * Enter remote functions on a private, ABI-aligned stack window. Keeping the
 * call below the interrupted RSP avoids clobbering its 128-byte red zone and
 * leaves the original register frame intact for restoration.
 */
static uintptr_t
pt_private_entry_rsp(uintptr_t interrupted_rsp) {
  return (interrupted_rsp & ~(uintptr_t)0xf) - (uintptr_t)0x108;
}


static long
pt_call(pid_t pid, intptr_t addr, ...) {
  struct reg jmp_reg;
  struct reg bak_reg;
  struct fpreg bak_fpreg;
  int have_fpreg;
  uintptr_t entry_rsp;
  va_list ap;

  if(pt_getregs(pid, &bak_reg)) {
    return -1;
  }
  have_fpreg = (pt_getfpregs(pid, &bak_fpreg) == 0);

  memcpy(&jmp_reg, &bak_reg, sizeof(jmp_reg));
  jmp_reg.r_rip = addr;
  entry_rsp = pt_private_entry_rsp((uintptr_t)bak_reg.r_rsp);
  jmp_reg.r_rsp = entry_rsp;

  va_start(ap, addr);
  jmp_reg.r_rdi = va_arg(ap, int64_t);
  jmp_reg.r_rsi = va_arg(ap, int64_t);
  jmp_reg.r_rdx = va_arg(ap, int64_t);
  jmp_reg.r_rcx = va_arg(ap, int64_t);
  jmp_reg.r_r8  = va_arg(ap, int64_t);
  jmp_reg.r_r9  = va_arg(ap, int64_t);
  va_end(ap);

  if(pt_setregs(pid, &jmp_reg)) {
    return -1;
  }

  // single step until the function returns
  while((uintptr_t)jmp_reg.r_rsp <= entry_rsp) {
    if(pt_step(pid)) {
      return -1;
    }
    if(pt_getregs(pid, &jmp_reg)) {
      return -1;
    }
  }

  // Restore registers, including floating-point and SIMD state.
  if(have_fpreg) {
    (void)pt_setfpregs(pid, &bak_fpreg);
  }
  if(pt_setregs(pid, &bak_reg)) {
    return -1;
  }

  return jmp_reg.r_rax;
}


long
pt_syscall(pid_t pid, int sysno, ...) {
  intptr_t addr = pt_resolve(pid, "HoLVWNanBBc");
  struct reg jmp_reg;
  struct reg bak_reg;
  struct fpreg bak_fpreg;
  int have_fpreg;
  uintptr_t entry_rsp;
  va_list ap;
  unsigned int step_count = 0;
  int trace = (sysno == 599);

  if(!addr) {
    if(trace) {
      klog_printf("pt_syscall: syscall stub resolution failed (pid=%d sysno=%d errno=%d)\n",
                  pid, sysno, errno);
    }
    return -1;
  } else {
    addr += 0xa;
  }

  if(pt_getregs(pid, &bak_reg)) {
    if(trace) {
      klog_printf("pt_syscall: initial PT_GETREGS failed (pid=%d sysno=%d errno=%d)\n",
                  pid, sysno, errno);
    }
    return -1;
  }
  have_fpreg = (pt_getfpregs(pid, &bak_fpreg) == 0);

  memcpy(&jmp_reg, &bak_reg, sizeof(jmp_reg));
  jmp_reg.r_rip = addr;
  jmp_reg.r_rax = sysno;
  entry_rsp = pt_private_entry_rsp((uintptr_t)bak_reg.r_rsp);
  jmp_reg.r_rsp = entry_rsp;

  va_start(ap, sysno);
  jmp_reg.r_rdi = va_arg(ap, int64_t);
  jmp_reg.r_rsi = va_arg(ap, int64_t);
  jmp_reg.r_rdx = va_arg(ap, int64_t);
  jmp_reg.r_r10 = va_arg(ap, int64_t);
  jmp_reg.r_r8  = va_arg(ap, int64_t);
  jmp_reg.r_r9  = va_arg(ap, int64_t);
  va_end(ap);

  if(pt_setregs(pid, &jmp_reg)) {
    if(trace) {
      klog_printf("pt_syscall: initial PT_SETREGS failed (pid=%d sysno=%d addr=%p errno=%d)\n",
                  pid, sysno, (void*)addr, errno);
    }
    return -1;
  }

  // single step until the function returns
  while((uintptr_t)jmp_reg.r_rsp <= entry_rsp) {
    if(pt_step(pid)) {
      if(trace) {
        klog_printf("pt_syscall: PT_STEP loop failed (pid=%d sysno=%d step=%u rip=%p rsp=%p errno=%d)\n",
                    pid, sysno, step_count, (void*)jmp_reg.r_rip,
                    (void*)jmp_reg.r_rsp, errno);
      }
      return -1;
    }
    step_count++;
    if(pt_getregs(pid, &jmp_reg)) {
      if(trace) {
        klog_printf("pt_syscall: loop PT_GETREGS failed (pid=%d sysno=%d step=%u errno=%d)\n",
                    pid, sysno, step_count, errno);
      }
      return -1;
    }
  }

  // Restore registers, including floating-point and SIMD state.
  if(have_fpreg) {
    (void)pt_setfpregs(pid, &bak_fpreg);
  }
  if(pt_setregs(pid, &bak_reg)) {
    if(trace) {
      klog_printf("pt_syscall: restoring PT_SETREGS failed (pid=%d sysno=%d steps=%u errno=%d)\n",
                  pid, sysno, step_count, errno);
    }
    return -1;
  }

  if(trace) {
    klog_printf("pt_syscall: syscall step completed (pid=%d sysno=%d steps=%u result=%ld)\n",
                pid, sysno, step_count, (long)jmp_reg.r_rax);
  }

  return jmp_reg.r_rax;
}


int
pt_jitshm_create(pid_t pid, intptr_t name, size_t size, int flags) {
  return (int)pt_syscall(pid, 0x215, name, size, flags);
}


int
pt_jitshm_alias(pid_t pid, int fd, int flags) {
  return (int)pt_syscall(pid, 0x216, fd, flags);
}


intptr_t
pt_mmap(pid_t pid, intptr_t addr, size_t len, int prot, int flags,
	int fd, off_t off) {
  return pt_syscall(pid, SYS_mmap, addr, len, prot, flags, fd, off);
}


int
pt_msync(pid_t pid, intptr_t addr, size_t len, int flags) {
  return (int)pt_syscall(pid, SYS_msync, addr, len, flags);
}


int
pt_munmap(pid_t pid, intptr_t addr, size_t len) {
  return (int)pt_syscall(pid, SYS_munmap, addr, len);
}


int
pt_mprotect(pid_t pid, intptr_t addr, size_t len, int prot) {
  return (int)pt_syscall(pid, SYS_mprotect, addr, len, prot);
}


int
pt_socket(pid_t pid, int domain, int type, int protocol) {
  return (int)pt_syscall(pid, SYS_socket, domain, type, protocol);
}


int
pt_setsockopt(pid_t pid, int fd, int level, int optname, intptr_t optval,
	      socklen_t optlen) {
  return (int)pt_syscall(pid, SYS_setsockopt, fd, level, optname, optval,
			 optlen, 0);
}

int
pt_bind(pid_t pid, int sockfd, intptr_t addr, socklen_t addrlen) {
  return (int)pt_syscall(pid, SYS_bind, sockfd, addr, addrlen);
}


ssize_t
pt_recvmsg(pid_t pid, int fd, intptr_t msg, int flags) {
  return (int)pt_syscall(pid, SYS_recvmsg, fd, msg, flags);
}


int
pt_close(pid_t pid, int fd) {
  return (int)pt_syscall(pid, SYS_close, fd);
}


int
pt_dup2(pid_t pid, int oldfd, int newfd) {
  return (int)pt_syscall(pid, SYS_dup2, oldfd, newfd);
}


int
pt_rdup(pid_t pid, pid_t other_pid, int fd) {
  return (int)pt_syscall(pid, 0x25b, other_pid, fd);
}


int
pt_pipe(pid_t pid, intptr_t pipefd) {
  intptr_t faddr = pt_resolve(pid, "-Jp7F+pXxNg");
  return (int)pt_call(pid, faddr, pipefd);
}


void
pt_perror(pid_t pid, const char *s) {
  intptr_t faddr = pt_resolve(pid, "9BcDykPmo1I");
  intptr_t addr = pt_call(pid, faddr);
  int err = pt_getint(pid, addr);
  char buf[255];

  strcpy(buf, s);
  strcat(buf, ": ");
  strcat(buf, strerror(err));
  puts(buf);
}


intptr_t
pt_sceKernelGetProcParam(pid_t pid) {
  intptr_t faddr = pt_resolve(pid, "959qrazPIrg");

  return pt_call(pid, faddr);
}

intptr_t
pt_getargv(pid_t pid) {
  intptr_t faddr = pt_resolve(pid, "FJmglmTMdr4");

  return pt_call(pid, faddr);
}

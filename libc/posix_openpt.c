/* Copyright (C) 2026 John Törnblom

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
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include <sys/sysctl.h>

#include "kexec.h"


/*
 * MSR holding the syscall entry point (LSTAR)
 */
#define MSR_LSTAR 0xc0000082


/*
 * Offsets to data in the kernel.
 */
#define KERNEL_OFFSET_LSTAR     0x1c0
#define KERNEL_OFFSET_TD_PROC   0x08
#define KERNEL_OFFSET_PROC_PFD  0x48
#define KERNEL_OFFSET_FD_OFILES 0x00


/*
 * Prototype for the data structure passed into kexec() to invoke
 * the kernel pty allocator.
 */
struct pts_req {
  int fd;
  int fflags;
  int err;
  intptr_t pts_alloc;
};


/*
 * LUT for the offset to pts_alloc().
 */
static const struct {
  uint32_t fw;
  uint32_t off;
} pts_alloc_offsets[] = {
  {0x5000000,  0x1cd60},  {0x5010000,  0x1cd60},  {0x5030000,  0x1cd60},
  {0x5050000,  0x1cd60},
  {0x5500000,  0x333920}, {0x5530000,  0x333820}, {0x5550000,  0x333b90},
  {0x5560000,  0x204130}, {0x6000000,  0x204130}, {0x6020000,  0x204130},
  {0x6200000,  0x204130},
  {0x6500000,  0x2ea710}, {0x6510000,  0x2ea710},
  {0x6700000,  0x2eaac0}, {0x6710000,  0x2eaac0}, {0x6720000,  0x2eaac0},
  {0x7000000,  0x8f3a0},  {0x7010000,  0x8f3a0},  {0x7020000,  0x8f3a0},
  {0x7500000,  0x3690b0}, {0x7510000,  0x3690b0}, {0x7550000,  0x3690b0},
  {0x8000000,  0x416180}, {0x8010000,  0x416180}, {0x8030000,  0x416180},
  {0x8500000,  0xbc300},  {0x8520000,  0xbc300},
  {0x9000000,  0x415f50},
  {0x9030000,  0x413ec0}, {0x9040000,  0x413ec0},
  {0x9500000,  0x334600}, {0x9510000,  0x334600}, {0x9600000,  0x334600},
  {0x10000000, 0x1161d0}, {0x10010000, 0x1161d0},
  {0x10500000, 0x34e0b0}, {0x10700000, 0x34e0b0}, {0x10710000, 0x34e0b0},
  {0x11000000, 0x41c230},
  {0x11020000, 0x41c250},
  {0x11500000, 0xb2970},  {0x11520000, 0xb2970},
  {0x12000000, 0xb2970},  {0x12020000, 0xb2970},
  {0x12500000, 0xb2970},  {0x12520000, 0xb2970},
  {0x13000000, 0xb2970},  {0x13020000, 0xb2970},  {0x13040000, 0xb2970},
  {0x13500000, 0xb2970},
};


/*
 * Get the offset to pts_alloc() inside the kernel.
 */
static off_t
pts_alloc_offset(void) {
  int mib[2] = {1, 38};
  uint32_t fw = 0;
  size_t size = sizeof(fw);

  if(sysctl(mib, 2, &fw, &size, 0, 0)) {
    return 0;
  }

  fw &= 0xffff0000u;

  for(size_t i=0; i<sizeof(pts_alloc_offsets)/sizeof(pts_alloc_offsets[0]); i++) {
    if(pts_alloc_offsets[i].fw == fw) {
      return pts_alloc_offsets[i].off;
    }
  }

  return 0;
}


/**
 * Invoke pts_alloc() inside the kernel.
 */
static int __attribute__((noinline))
kexec_pts_alloc(struct thread *td, kexec_args_t *args) {
  volatile struct pts_req *req = (volatile struct pts_req *)args->arg1;
  int (*pts_alloc)(int fflags, struct thread *td, void *file);
  uint64_t kernel_base;
  uint64_t filedesc;
  uint32_t lstar_lo;
  uint32_t lstar_hi;
  uint64_t ofiles;
  uint64_t lstar;
  uint64_t proc;
  uint64_t file;

  if(!req) {
    return 0;
  }

  if(!req->pts_alloc) {
    req->err = ENOSYS;
    return 0;
  }

  if(!(proc=*(uint64_t*)((char*)td+KERNEL_OFFSET_TD_PROC))) {
    req->err = EINVAL;
    return 0;
  }

  if(!(filedesc=*(uint64_t*)((char*)proc+KERNEL_OFFSET_PROC_PFD))) {
    req->err = EINVAL;
    return 0;
  }

  if(!(ofiles=*(uint64_t*)(filedesc+KERNEL_OFFSET_FD_OFILES))) {
    req->err = EINVAL;
    return 0;
  }

  if(!(file=*(uint64_t*)(ofiles+8 * (uint64_t)(unsigned)req->fd))) {
    req->err = EBADF;
    return 0;
  }

  asm volatile("rdmsr" : "=a"(lstar_lo), "=d"(lstar_hi) : "c"(MSR_LSTAR));
  lstar = ((uint64_t)lstar_hi << 32) | lstar_lo;
  kernel_base = lstar - KERNEL_OFFSET_LSTAR;

  pts_alloc = (int (*)(int, struct thread *, void *))(kernel_base + req->pts_alloc);
  req->err = pts_alloc(req->fflags, td, (void *)file);

  return 0;
}


/*
 * Grab a placeholder fd.
 */
static int
pts_open_placeholder_fd(int flags) {
  static const char *const nodes[] = {"/dev/null", "/dev/zero"};
  int fd;

  for(size_t i=0; i<sizeof(nodes)/sizeof(nodes[0]); i++) {
    if((fd=open(nodes[i], (flags & O_ACCMODE) | O_NOCTTY)) >= 0) {
      return fd;
    }
  }

  return dup(STDIN_FILENO);
}


int
posix_openpt(int flags) {
  struct pts_req req = {.err = EINVAL};
  int err;

  switch(flags & O_ACCMODE) {
  case O_RDONLY:
    req.fflags = FREAD;
    break;

  case O_WRONLY:
    req.fflags = FWRITE;
    break;

  default:
    req.fflags = FREAD | FWRITE;
    break;
  }

  if(!(req.pts_alloc=pts_alloc_offset())) {
    errno = ENOSYS;
    return -1;
  }

  if((req.fd=pts_open_placeholder_fd(flags)) < 0) {
    return -1;
  }

  if((err=kexec(kexec_pts_alloc, (long)(uintptr_t)&req)) < 0) {
    close(req.fd);
    errno = -err;
    return -1;
  }

  if(req.err) {
    close(req.fd);
    errno = req.err;
    return -1;
  }

  return req.fd;
}

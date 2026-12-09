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

#include <unistd.h>

#include "kexec.h"

#define SYS_kexec 11


int
kexec(int (*fn)(struct thread*, kexec_args_t*), ...) {
  long a1 = 0, a2 = 0, a3 = 0, a4 = 0, a5 = 0;
  __builtin_va_list ap;
  int err;

  __builtin_va_start(ap, fn);
  a1 = __builtin_va_arg(ap, long);
  a2 = __builtin_va_arg(ap, long);
  a3 = __builtin_va_arg(ap, long);
  a4 = __builtin_va_arg(ap, long);
  a5 = __builtin_va_arg(ap, long);
  __builtin_va_end(ap);

  if((err=__syscall(SYS_kexec, (long)fn, a1, a2, a3, a4, a5)) < 0) {
    return err;
  }

  return 0;
}


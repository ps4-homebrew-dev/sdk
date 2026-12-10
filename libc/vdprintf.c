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

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


int
vdprintf(int fd, const char * __restrict fmt, va_list ap) {
  char *buf = 0;
  int len;
  int off = 0;
  ssize_t n;

  if((len=vasprintf(&buf, fmt, ap)) < 0) {
    return -1;
  }

  while(off < len) {
    if((n=write(fd, buf + off, len - off)) < 0) {
      free(buf);
      return -1;
    }
    off += n;
  }

  free(buf);

  return len;
}

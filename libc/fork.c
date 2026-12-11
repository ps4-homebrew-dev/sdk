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


pid_t __sys_fork(void);


/**
 * A child process must reset its budget before it can do much else on the
 * PS4, so do that right after the fork.
 **/
pid_t
fork(void) {
  pid_t pid;

  if(!(pid=__sys_fork())) {
    syscall(0x23b, 0);
  }

  return pid;
}


/**
 * vfork() shares the address space (and stack) with the parent, and the
 * child would return through the wrapper's frame, which the parent then
 * returns through again. Fall back to a regular fork() instead.
 **/
pid_t
vfork(void) {
  return fork();
}

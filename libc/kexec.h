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

#pragma once


/**
 * Forward declaration of the data structure used by FreeBSD to capture the state
 * of kernel threads.
 **/
struct thread;


/**
 * Arguments passed to the kexec syscall.
 **/
typedef struct kexec_args {
  int (*fn)(struct thread*, struct kexec_args*);
  long arg1;
  long arg2;
  long arg3;
  long arg4;
  long arg5;
} kexec_args_t;


/**
 * Invoke the given function from kernel space.
 **/
int kexec(int (*fn)(struct thread*, kexec_args_t*), ...);

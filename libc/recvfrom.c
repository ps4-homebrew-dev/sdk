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

#include <sys/types.h>
#include <sys/socket.h>


ssize_t __sys_recvfrom(int, void *, size_t, int, struct sockaddr *,
		       socklen_t *);


/**
 * The PS4 does not return the address of the sender when peeking at a
 * datagram with a zero-length buffer, which is a common way to find out
 * where the next datagram comes from. Peek at one byte instead.
 **/
ssize_t
recvfrom(int fd, void *buf, size_t len, int flags,
	 struct sockaddr * __restrict from, socklen_t * __restrict fromlen) {
  char c;
  ssize_t r;

  if(len || !(flags & MSG_PEEK) || !from) {
    return __sys_recvfrom(fd, buf, len, flags, from, fromlen);
  }

  if((r=__sys_recvfrom(fd, &c, sizeof c, flags, from, fromlen)) < 0) {
    return r;
  }

  return 0;
}

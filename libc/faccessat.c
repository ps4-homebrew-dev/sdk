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
#include <unistd.h>

#include <sys/stat.h>
#include <sys/syscall.h>


static int
check_mode(const struct stat *st, uid_t uid, int mode) {
  mode_t bits = 0;

  if(mode == F_OK) {
    return 0;
  }

  if(st->st_uid == uid) {
    bits = (st->st_mode >> 6) & 7;
  } else if(st->st_gid == getegid() || st->st_gid == getgid()) {
    bits = (st->st_mode >> 3) & 7;
  } else {
    bits = st->st_mode & 7;
  }

  if((mode & bits) != mode) {
    errno = EACCES;
    return -1;
  }

  return 0;
}


/**
 * The PS4 kernel may not have the faccessat syscall.
 **/
int
faccessat(int fd, const char *path, int mode, int flag) {
  struct stat st;
  uid_t uid;

  if(syscall(SYS_faccessat, fd, path, mode, flag) == 0) {
    return 0;
  }
  if(errno != ENOSYS) {
    return -1;
  }

  if(flag & ~(AT_EACCESS | AT_SYMLINK_NOFOLLOW)) {
    errno = EINVAL;
    return -1;
  }

  if(!(flag & AT_SYMLINK_NOFOLLOW) && (fd == AT_FDCWD || path[0] == '/') &&
     (!(flag & AT_EACCESS) ||
      (geteuid() == getuid() && getegid() == getgid()))) {
    return access(path, mode);
  }

  if(fstatat(fd, path, &st, flag & AT_SYMLINK_NOFOLLOW)) {
    return -1;
  }
  uid = (flag & AT_EACCESS) ? geteuid() : getuid();

  return check_mode(&st, uid, mode);
}

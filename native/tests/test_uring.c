#define _GNU_SOURCE

#include <linux/io_uring.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>


int main(void){
  printf("Hello io_uring\n");
  struct io_uring_params params = {0};

  int fd = syscall(SYS_io_uring_setup, 8, &params);

  if (fd < 0) {
    perror("io_uring_setup");
    return 1;
  }

  printf("fd: %d\n", fd);
  printf("SQ entries: %u\n", params.sq_entries);
  printf("CQ entries: %u\n", params.cq_entries);

  close(fd);

  return 0;
}

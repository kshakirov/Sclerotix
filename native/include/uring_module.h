#pragma once

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <linux/io_uring.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdint.h>



typedef struct{
  void* sq_ring;
  void* cq_ring;
  struct io_uring_sqe* sqes;
    
}Uring_data;


typedef struct {
  uint64_t user_id;
  int32_t result;
}Read_result;



int uring_init( struct io_uring_params* params, Uring_data* uring_data );
void uring_destroy(int ring_fd, struct io_uring_params* params , Uring_data*   uring_data);
long submit_task(int ring_fd, Uring_data* uring_data, struct io_uring_params* params, const int file_fd, const int user_data, char* buf, size_t buf_size, size_t offset, int read);
int get_completion(Uring_data* uring_data,  struct io_uring_params* params,  Read_result *out);

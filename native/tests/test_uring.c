#define _GNU_SOURCE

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



int uring_init( struct io_uring_params* params, Uring_data* uring_data ){

  int ring_fd = syscall(SYS_io_uring_setup, 8, params);

  if (ring_fd < 0) {
    perror("io_uring_setup");
    return -1;
  }
    
  size_t sq_size = params->sq_off.array
    + params->sq_entries * sizeof(__u32);
  size_t cq_size = params->cq_off.cqes
    + params->cq_entries * sizeof(struct io_uring_cqe);
  size_t sqes_size = params->sq_entries
    * sizeof(struct io_uring_sqe);
  uring_data->sq_ring = mmap(
			     NULL,
			     sq_size,
			     PROT_READ | PROT_WRITE,
			     MAP_SHARED,
			     ring_fd,
			     IORING_OFF_SQ_RING
			     );
  
  if (uring_data->sq_ring == MAP_FAILED) {
    perror("mmap SQ");
    close(ring_fd);
    return -1;
  }

  uring_data->cq_ring = mmap(
			     NULL,
			     cq_size,
			     PROT_READ | PROT_WRITE,
			     MAP_SHARED,
			     ring_fd,
			     IORING_OFF_CQ_RING
			     );
  
  if (uring_data->cq_ring == MAP_FAILED) {
    perror("mmap SQ");
    munmap(uring_data->sq_ring, sq_size);
    close(ring_fd);
    return -1;
  }

  uring_data->sqes = mmap(
			  NULL,
			  sqes_size,
			  PROT_READ | PROT_WRITE,
			  MAP_SHARED,
			  ring_fd,
			  IORING_OFF_SQES
			  );
  
  if (uring_data->sqes == MAP_FAILED) {
    perror("mmap SQ");
    munmap(uring_data->sq_ring, sq_size);
    munmap(uring_data->cq_ring, cq_size);
    close(ring_fd);
    return -1;
  }

  return ring_fd ;
}

void uring_destroy(int ring_fd, struct io_uring_params* params , Uring_data*   uring_data){
  size_t sq_size = params->sq_off.array
    + params->sq_entries * sizeof(__u32);
  size_t cq_size = params->cq_off.cqes
    + params->cq_entries * sizeof(struct io_uring_cqe);
  size_t sqes_size = params->sq_entries
    * sizeof(struct io_uring_sqe);
  munmap(uring_data->sq_ring, sq_size);
  munmap(uring_data->cq_ring, cq_size);
  munmap(uring_data->sqes, sqes_size);
  
  close(ring_fd);

}


long submit_read(int ring_fd, Uring_data* uring_data, struct io_uring_params* params, const int file_fd, const int user_data, char* buf, size_t buf_size, size_t offset){
  unsigned char *sq_base = uring_data->sq_ring;

  __u32 *sq_head = (__u32 *)(sq_base + params->sq_off.head);

  __u32 *sq_tail = (__u32 *)(sq_base + params->sq_off.tail);

  __u32 *sq_mask = (__u32 *)(sq_base + params->sq_off.ring_mask);

  __u32 *sq_entries = (__u32 *)(sq_base + params->sq_off.ring_entries);

  __u32 *sq_array = (__u32 *)(sq_base + params->sq_off.array);

  /* printf("SQ head: %u\n", *sq_head); */
  /* printf("SQ tail: %u\n", *sq_tail); */
  /* printf("SQ mask: %u\n", *sq_mask); */
  /* printf("SQ entries: %u\n", *sq_entries); */


  unsigned char *cq_base = uring_data->cq_ring;

  __u32 *cq_head = (__u32 *)(cq_base + params->cq_off.head);

  __u32 *cq_tail = (__u32 *)(cq_base + params->cq_off.tail);

  __u32 *cq_mask = (__u32 *)(cq_base + params->cq_off.ring_mask);

  __u32 *cq_entries = (__u32 *)(cq_base + params->cq_off.ring_entries);
 
  struct io_uring_cqe *cqes =
    (struct io_uring_cqe *)(cq_base + params->cq_off.cqes);
  /* printf("CQ head: %u\n", *cq_head); */
  /* printf("CQ tail: %u\n", *cq_tail); */
  /* printf("CQ mask: %u\n", *cq_mask); */
  /* printf("CQ entries: %u\n", *cq_entries); */


  int index = *sq_tail & *sq_mask;
  
  //  char buf[1024];
  //  printf("Creating the taskg, getting the free sqe index [%d] by tail[%ul] & mask[%ul]  \n", index, *sq_tail, *sq_mask);
  
  struct io_uring_sqe *sqe = &uring_data->sqes[index];

  memset(sqe, 0, sizeof(*sqe));
  sqe->opcode = IORING_OP_READ;
  sqe->fd=file_fd;
  sqe->addr=(__u64)(uintptr_t)buf;
  sqe->len=buf_size;
  sqe->user_data = user_data;
  sqe->off = offset;

  sq_array[index]= index;
  __atomic_store_n(sq_tail, *sq_tail + 1, __ATOMIC_RELEASE);


  long ret = syscall(
		     SYS_io_uring_enter,
		     ring_fd,
		     1,
		     0,
		     0,
		     NULL,
		     0
		     );

  if (ret < 0) {
    perror("Error submitting the read task, quitting ...\n");
    
    return -1;
  }

  return ret;
}


typedef struct {
  uint64_t user_id;
  int32_t result;
}Read_result;

int get_completion(Uring_data* uring_data,  struct io_uring_params* params,  Read_result *out){
  unsigned char *cq_base = uring_data->cq_ring;
  __u32 *cq_head = (__u32 *)(cq_base + params->cq_off.head);
  __u32 *cq_tail = (__u32 *)(cq_base + params->cq_off.tail);
  __u32 *cq_mask = (__u32 *)(cq_base + params->cq_off.ring_mask);
  __u32 *cq_entries = (__u32 *)(cq_base + params->cq_off.ring_entries);
  __u32 head = __atomic_load_n(cq_head, __ATOMIC_RELAXED);
  __u32 tail = __atomic_load_n(cq_tail, __ATOMIC_ACQUIRE);

  /* printf("CQ head: %u\n", head); */
  /* printf("CQ tail: %u\n", tail); */
  struct io_uring_cqe *cqes =
    (struct io_uring_cqe *)(cq_base + params->cq_off.cqes);
  if (head == tail)
    return 0;
  else {
    struct io_uring_cqe *cqe = &cqes[head & *cq_mask];

    /* printf("user_data: %llu\n", */
    /*        (unsigned long long)cqe->user_data); */
 
    /* printf("result: %d\n", cqe->res); */
    /* printf("flags: %u\n", cqe->flags); */
   
    out->result = cqe->res;
    out->user_id = cqe->user_data;
    
    __atomic_store_n(cq_head, head + 1, __ATOMIC_RELEASE);
    return 1;
  }


}


int main(void){
  printf("Hello io_uring\n");
  Uring_data uring_data;
  struct io_uring_params params = {0};
  int ring_fd = uring_init(&params, &uring_data);
  if(ring_fd == -1){
    perror("Can't init io_uring,quitting\n");
    exit(1);
  }
  //  printf("Shared memory address of sq_ring is %p\n", uring_data.sqes);
  //printf("Now reading from mmaped memory  ");
  int file_fd = open("test.txt", O_RDONLY);

  if( file_fd > -1){
    printf("File is open correctly \n");
    //read(f, buf, 1024);
  }else {
    perror("Can't open the file\n");
    return 1;;
  }

  char buf[1024];
  size_t offset = 0;
  bool try = true;
  while(try){
    long ret = submit_read(ring_fd, &uring_data, &params, file_fd, 42, buf, sizeof(buf), offset);
    if (ret == -1){
      uring_destroy(ring_fd,&params,&uring_data );
      close(file_fd);
      exit(1);
    }
    printf("Submitted: %ld\n", ret);
    
    while(true){
      Read_result out;
      int read_check = get_completion(&uring_data, &params, &out);
      if(read_check > 0){
	if(out.result > 0){
	  fwrite(buf, 1, out.result, stdout);
	  offset += out.result;
	  printf("Read %d, offset now is %lu\n", out.result, offset);
	  //close(file_fd);
	  break;
	}else if(out.result==0){
	  printf("EOF reached\n");
	  close(file_fd);
	  try = false;
	  break;
	}else{
	  printf("an error\n");
	  close(file_fd);
	  try=false;
	  break;
	}

      }else {
	printf("Waiting for uring to complete\n");
      }
    }
  }
  uring_destroy(ring_fd,&params,&uring_data );
  return 0;
}

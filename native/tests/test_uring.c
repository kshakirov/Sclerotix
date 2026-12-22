#include "../include/uring_module.h"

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
  int try = true;
  while(try){
    long ret = submit_task(ring_fd, &uring_data, &params, file_fd, 42, buf, sizeof(buf), offset, true);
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

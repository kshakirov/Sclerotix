#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "../include/uring_module.h"


//here we keep the uring state in C only
static Uring_data uring_data;
static struct io_uring_params params = {0};
static int ring_fd = -1;


static PyObject* py_uring_init(){
  ring_fd =uring_init(&params, &uring_data);
  return PyLong_FromLong(ring_fd);
}


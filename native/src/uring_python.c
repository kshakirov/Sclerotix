#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "../include/uring_module.h"


//here we keep the uring state in C only
static Uring_data uring_data;
static struct io_uring_params params = {0};
static int ring_fd = -1;


static PyObject* py_uring_init(PyObject* self, PyObject* args){
  ring_fd =uring_init(&params, &uring_data);
  return PyLong_FromLong(ring_fd);
}

static PyObject* py_uring_destroy(PyObject* self, PyObject* args){
  uring_destroy(ring_fd, &params, &uring_data);
  Py_RETURN_NONE;
}

static PyObject* py_uring_submit_task(PyObject* self, PyObject* args){
  int file_fd;
  int user_data;
  Py_buffer view;
  int read;
  int offset;
  if(!PyArg_ParseTuple(args, "iiw*ip", &file_fd,&user_data,&view,&offset,&read)){
      return  NULL;
    }
  char *buf = (char *)view.buf;
  Py_ssize_t len = view.len;
  if(offset < 0){
    offset = 0;
  }
  long r = submit_task(ring_fd, &uring_data, &params, file_fd, user_data, buf, len, (size_t)offset, read);
  PyBuffer_Release(&view);
  if(r > -1){
    return PyLong_FromLong(r);
  }else {
    PyErr_SetString(PyExc_RuntimeError, "py_uring_sumbit_read: can't submit read task");
    return NULL;
  }
     
}


static PyObject* py_uring_get_completion(PyObject* self, PyObject* args){

    Read_result out;

    int ready = get_completion(&uring_data, &params, &out);
    if(ready == 0){
      Py_RETURN_NONE;
    }else{
      PyObject * t = PyTuple_New(2);
      PyTuple_SetItem(t, 0, PyLong_FromUnsignedLong(out.user_id));
      PyTuple_SetItem(t, 1, PyLong_FromLong(out.result));
      return t;
    }
}



static PyMethodDef uring_methods[] = {
  {"py_uring_init",py_uring_init, METH_NOARGS,"initialize io_uring"},
  {"py_uring_destroy",py_uring_destroy, METH_NOARGS,"destroy io_uring"},
  {"py_uring_submit_task",py_uring_submit_task,METH_VARARGS ,"submitting read task to  io_uring"},
  {"py_uring_get_completion",py_uring_get_completion,METH_NOARGS ,"checking  tas k  io_uring completed or not 0, if yes returns read bytes"},
  {NULL, NULL, 0, NULL}
};

static PyModuleDef uring_module = {.m_name="sclerotix_native",.m_base=PyModuleDef_HEAD_INIT,.m_methods=uring_methods,.m_size=-1};


PyMODINIT_FUNC PyInit_sclerotix_native(void){
  return PyModule_Create(&uring_module);
}

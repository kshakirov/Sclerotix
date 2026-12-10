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




static PyMethodDef uring_methods[] = {
  {"py_uring_init",py_uring_init, METH_NOARGS,"initialize io_uring"},
  {"py_uring_destroy",py_uring_destroy, METH_NOARGS,"destroy io_uring"},
  {NULL, NULL, 0, NULL}
};

static PyModuleDef uring_module = {.m_name="sclerotix_native",.m_base=PyModuleDef_HEAD_INIT,.m_methods=uring_methods,.m_size=-1};


PyMODINIT_FUNC PyInit_sclerotix_native(void){
  return PyModule_Create(&uring_module);
}

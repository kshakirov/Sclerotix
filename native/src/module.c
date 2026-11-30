#define PY_SSIZE_T_CLEAN
#include <Python.h>

static PyObject *hello(PyObject *self, PyObject *args)
{
    (void)self;
    (void)args;
    return PyUnicode_FromString("Hello from Sclerotix native");
}

static PyMethodDef methods[] = {
    {"hello", hello, METH_NOARGS, "Check the native module connection."},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "sclerotix_native",
    .m_size = -1,
    .m_methods = methods
};
PyMODINIT_FUNC PyInit_sclerotix_native(void)
{
    return PyModule_Create(&module);
}

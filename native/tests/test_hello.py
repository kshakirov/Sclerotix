import sclerotix_native

assert sclerotix_native.py_uring_init() >= 0
print("native returns ring: OK")

assert sclerotix_native.py_uring_destroy() is None

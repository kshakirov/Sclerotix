import sclerotix_native

assert sclerotix_native.py_uring_init() >= 0
print("native returns ring: OK")

fd = open("test.txt","r")
buf =bytearray(1024)
buf_size=1024

assert sclerotix_native.py_uring_submit_read(fd.fileno(),42,buf,buf_size, 0) >= -1

assert sclerotix_native.py_uring_destroy() is None

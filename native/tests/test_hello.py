import sclerotix_native

assert sclerotix_native.py_uring_init() >= 0
print("native returns ring: OK")

fd = open("test.txt","r")
buf =bytearray(1024)
buf_size=1024

assert sclerotix_native.py_uring_submit_read(fd.fileno(),42,buf, 0) >= -1

print(sclerotix_native.py_uring_get_completion())

assert sclerotix_native.py_uring_destroy() is None

import sclerotix_native

assert sclerotix_native.py_uring_init() >= 0
print("native returns ring: OK")

fd = open("test.txt","r")
buf =bytearray(1024)
buf_view= memoryview(buf)
buf_size=1024
offset = 0
while True:
    submission_result = sclerotix_native.py_uring_submit_task(fd.fileno(),42,buf_view, offset,1)
    if submission_result != 1:
        print("Can't submit exiting")
        break
    
    completion_result = None
    while completion_result is None:
        completion_result = sclerotix_native.py_uring_get_completion()

    print(completion_result)
    if completion_result[1]==0:
        break
    elif completion_result[1] < 0:
        print("Can't get completion an error")
        break
    
    offset += completion_result[1]
     
         
     

assert sclerotix_native.py_uring_destroy() is None

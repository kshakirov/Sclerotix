import select
from collections import deque
import lib.event_pool.session as s
import lib.parsing.factory as f
from lib.handling.handler import make_router
from lib.handling.user_handlers import get,post,put
import time
import heapq
import sclerotix_native

print("Evnet pool")

ROUTES={}
UINT64_MODULUS = 2**64
deadlines = []
io_operations_monotonic_counter = -2
uring_fd = sclerotix_native.py_uring_init()
RESPONSE_OK = memoryview(
    b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"
)

@post(ROUTES, b"/index.html")
def handle_post(request_state, arena_fragment, finished, context):
    if arena_fragment:
        context["body_bytes"] = context.get("body_bytes", 0) + len(arena_fragment)
    if finished:
        return RESPONSE_OK

#ROUTES = {(f.hp.Methods.POST, b"/index.html"): handle_post}
@get(ROUTES,b"/user/list")
def test_get(header_data,  arena, finished, ctx):
    def callback(buf_view):
        print("callback")
        print(bytes(buf_view).decode('utf-8'))
        
    print(f"Working inside the handler, args are hd {len(header_data)}, arena len {len(arena)}, finished parsing {finished} ctx {len(ctx)}")
    if "work" in ctx:
        if ctx["work"] > 10:
            print("ctx working")
    else:
        ctx["work"] = 1
    ctx['io_operation']['path'] = "test.txt"
    ctx['io_operation']['callback'] = callback
    return RESPONSE_OK

print(ROUTES)
resolve_handler = make_router(ROUTES)[0]
sessions = {}

server_sock, sock_fd = s.init("127.0.0.1",18082,1024)
s.create_accept_session(server_sock,sock_fd,sessions)

BUDGET= 128


run_queue = deque()
epoll = select.epoll()
epoll.register(uring_fd, select.EPOLLIN)
epoll.register(sock_fd, select.EPOLLIN)
while True:
    if len(run_queue)> 0:
        timeout = 0 
    elif len(deadlines) > 0:
        (deadline, _) = deadlines[0]
        timeout = deadline - time.monotonic()
        if timeout < 0:
            timeout = 0
    else:
        timeout = -1 

    events = epoll.poll(timeout)
    for fd, event in events:
        if fd == uring_fd:
            unsigned_user_id = 0
            while not unsigned_user_id is None:
                result  = sclerotix_native.py_uring_get_completion()
                if result:
                    unsigned_user_id, read_bytes = result
                    signed_user_id = unsigned_user_id - UINT64_MODULUS
                    session =sessions.get(signed_user_id)
                    if session:
                        print("completion")
                        session["queued"]= True
                        session['read_bytes'] = read_bytes
                        session['step'] = session['file_read_step']
                        run_queue.append(session)
                else:
                    break

        session = sessions.get(fd)
        if session and  not session["queued"]:
            session["queued"] = True
            run_queue.append(session)

    for _ in range(BUDGET):
        if len(deadlines) > 0:
            (timeout, session_id) = deadlines[0]
            if time.monotonic()  - timeout >= 0:
                session = sessions.get(session_id)
                if session:
                    session['step'] = session['timeout_step']
                    if not session["queued"]:
                        session["queued"] = True
                        run_queue.append(session)
                heapq.heappop(deadlines)

        if not run_queue:
            break

        session = run_queue.popleft()
        session["queued"] = False
        if session["type"]== s.SESSION_TYPE_ACCEPT:
            action, client_socket_fd,socket_data  = s.session_step(session)
            if action == s.STATE_ACCEPTED:
                s.create_client_session(sessions,client_socket_fd,socket_data, resolve_handler)
                epoll.register(client_socket_fd, select.EPOLLIN)
                client_session = sessions.get(client_socket_fd)
                if client_session:
                    heapq.heappush(deadlines, (client_session['deadline'], client_socket_fd))
        else:
            action  = s.session_step(session)
                
            if action == s.STATE_WAIT_READ:
                epoll.modify(session["socket_fd"],  select.EPOLLIN)
            elif action == s.STATE_WAIT_WRITE:
                epoll.modify(session["socket_fd"], select.EPOLLOUT)
            elif action == s.STATE_WAIT_HANDLE:
                session["queued"] = True
                run_queue.append(session)
            elif action in (s.STATE_DONE, s.STATE_ERROR):
                epoll.unregister(session['socket_fd'])
                s.session_step(session)
                session['finished'] = time.monotonic()
                del sessions[session["socket_fd"]]
            elif action == s.STATE_URING_READ_DONE:
                parent_fd = session['parent_fd']
                print(f"parent fd here {parent_fd}")
                parent_session = sessions[parent_fd]
                parent_session['step'] = parent_session['write_step']
                epoll.modify(session['parent_fd'], select.EPOLLOUT)
            elif action == s.STATE_URING_WAIT_READ:
                print("put it to completion")
                session["queued"] = True
                 #session['update_file_read_step']()
                run_queue.append(session)
            elif action == s.STATE_URING_PARTIAL_READ:
                print("callback is called")
                #session["queued"] = True
                session["step"] = session['file_read_step']
                #run_queue.append(session)    
            elif action == s.STATE_URING_ERROR:
                parent_fd = session['parent_fd']
                fd_file = session.get('fd_file')
                if fd_file:
                    fd_file.close()
                sessions.pop(session.get('user_id'), None)
                parent_session = sessions.get(parent_fd)
                if parent_session:
                    parent_session['step'] = parent_session['io_error_step']
                #epoll.unregister(session[parent_fd])
                if parent_session and not parent_session['queued']:
                    parent_session['queued'] = True
                    run_queue.append(parent_session)
            elif action == s.STATE_CREATE_READ_TASK:
                io_operation = session['ctx'].get("io_operation")
                if io_operation:
                    print(f"create task parent fd= {session['socket_fd']}")
                    path = io_operation["path"]
                    callback = io_operation["callback"]
                    result = s.create_file_read_task(
                        sessions, session["socket_fd"], path, callback,
                        io_operations_monotonic_counter
                    )
                    if result == s.STATE_URING_ERROR:
                        session['step'] = session['io_error_step']
                        if not session['queued']:
                            session['queued'] = True
                            run_queue.append(session)
#                    session[io_operations_monotonic_counter]["queued"] = True
#                    run_queue.append(session)
                    io_operations_monotonic_counter -= 1

                else:
                    #report error fail the task
                    pass
                
            else:
               print(action)

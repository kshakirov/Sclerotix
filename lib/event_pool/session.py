import socket
import select
from typing import Dict, Any
import lib.parsing.factory as f
import time
import sclerotix_native


SESSION_TYPE_ACCEPT=0
SESSION_TYPE_CLIENT=1
SESSION_TYPE_URING =2
STATE_ACCEPTED=0

STATE_WAIT_READ = 1
STATE_WAIT_WRITE = 2
STATE_YIELD = 3
STATE_DONE= 4
STATE_ERROR = 5

STATE_WAIT_HANDLE = 7
STATE_CREATE_READ_TASK=8
STATE_URING_WAIT_READ=9
STATE_URING_READ_DONE=10
STATE_URING_ERROR=11
STATE_URING_PARTIAL_READ=12
TTL_SECONDS = 60.0


def init(host,port,quant):
    server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server_socket.bind((host, port))
    server_socket.listen(quant)
    server_socket.setblocking(False)
    server_fd = server_socket.fileno()
    return server_socket, server_fd


    
def session_step(session):
    return session["step"]()

def create_accept_session(server_socket,server_fd,sessions):

        session = {}
        sessions[server_fd]= session
        session["type"]= SESSION_TYPE_ACCEPT
        def accept_step():
            try:
                client_socket, client_addr = server_socket.accept()
                client_socket.setblocking(False)
                c_fd = client_socket.fileno()
                return STATE_ACCEPTED, c_fd, (client_socket, client_addr)
            
            except BlockingIOError:
                return STATE_WAIT_READ, None, None
    
        session["step"]  = accept_step
        session["queued"] = False
        session["created"] = time.monotonic()
        session["deadline"] = session['created'] + TTL_SECONDS
        session["finished"] = None
        



def create_client_session(sessions, c_fd, socket_data, resolve_handler):
    (client_socket, client_addr) = socket_data
    session = {
        "socket": client_socket,
        "socket_fd": c_fd,
        "addr": client_addr,
        "feed": f.make_streaming_request_parser(),
        "response": None,
        "type": SESSION_TYPE_CLIENT,
        
        "ctx": {"io_operation":{}},
        "resolve": resolve_handler,
        "queued" : False,
        "data":{ #just declaring for clarity 
            "status": None,
            "arena":None,
            "recognizing_data":None,
            "handler": None,
            "response": None
        }
        
    }
    session["created"] = time.monotonic()
    session["deadline"] = session['created'] + TTL_SECONDS
    session["finished"] = None
    
    sessions[c_fd] = session

    def clean_up_closed_connection():
        sock = session["socket"]
        sock.close()
    
    def read_step():
        try:
            data = session["socket"].recv(1024) #must be quant here
            if data:
                session["data"]["status"],session["data"]["arena"],session["data"]["recognizing_data"] = session['feed'](data)
                if session["data"]["recognizing_data"]['url']['done']:
                    url = session["data"]["recognizing_data"]['url']
                    handler, params = session['resolve'](
                        memoryview(url['buffer'])[:url['length']],
                        session["data"]["recognizing_data"]['methods']['guess']
                    )
                    session["data"]['handler'] = handler
                    session['ctx']['params'] = params
                    session["step"] = handle_step
                    return STATE_WAIT_HANDLE
                if session["data"]["status"]== f.ParserResult.ERROR:
                    session['step'] = error_step
                    return STATE_ERROR
                return STATE_WAIT_READ
            else:
                #connection closed by client maybe
                session['step'] = error_step
                return STATE_ERROR
        except BlockingIOError:
            return STATE_WAIT_READ
        except ConnectionResetError:
            session['step'] = error_step
            return STATE_ERROR
    def write_step():
        sock = session["socket"]
        pending_response = session['data']['response']

        if pending_response:
            try:
                sent_bytes = sock.send(pending_response)
                if sent_bytes < len(pending_response):
                    session['data']['response'] = pending_response[sent_bytes:]
                    session['step'] = write_step
                    return STATE_WAIT_WRITE
                else:
                    # Ответ полностью ушёл — закрываем соединение (Keep-Alive сделаем позже)
                    session['step'] = done_step
                    return STATE_DONE
            except BlockingIOError:
                return STATE_WAIT_WRITE
            except ConnectionResetError:
                session['step'] = error_step
                return STATE_ERROR
        else:
            # Ответ пустой
            session['step'] = done_step
            return STATE_DONE
    def done_step():
        clean_up_closed_connection()
    def error_step():
        clean_up_closed_connection()
    def io_error_step():
        session['data']['response'] = (
            b"HTTP/1.1 500 Internal Server Error\r\n"
            b"Content-Length: 0\r\n"
            b"Connection: close\r\n\r\n"
        )
        session['step'] = write_step
        return STATE_WAIT_WRITE
    def timeout_step():
        session["step"] = error_step
        return STATE_ERROR
    def handle_step():
        if session["data"]["status"] == f.ParserResult.NEED_MORE_DATA:
            if session["data"].get('handler'):
                session['data']['handler'](session['data']['recognizing_data'], session['data']['arena'], False, session['ctx'])
                session["step"] = read_step
                return STATE_WAIT_READ
            else:
                session["step"] = read_step
                return STATE_WAIT_READ
        elif session["data"]['status'] == f.ParserResult.ERROR:
                #clean_up_closed_connection(fd) later to
            session["step"] = error_step
            return STATE_ERROR

        elif session["data"]['status'] == f.ParserResult.BODY_PARSING_FINISHED:
            if session['data'].get('handler'):
                session['data']['response'] = session['data']['handler'](session['data']['recognizing_data'], session['data']['arena'], True, session['ctx'])
                io_operation_path = session['ctx']['io_operation'].get('path')
                if io_operation_path:
                    return STATE_CREATE_READ_TASK
            session["step"] = write_step    
            return STATE_WAIT_WRITE

        
                                          
                                          
            
            
        
    session["read_step"]= read_step
    session["write_step"] = write_step
    session["handle_step"] = handle_step
    session["error_step"] = error_step
    session["timeout_step"] = timeout_step

    session["step"] = session["read_step"]
    session["io_error_step"] = io_error_step


    
def create_file_read_task(sessions, parent_fd, path, callback, monotonic_int):

    def file_read_step():
        if session['read_bytes'] == 0:
            #all read
            return STATE_URING_READ_DONE
        elif session['read_bytes'] < 0:
            return STATE_URING_ERROR
        else:
            result = session['callback'](session['buf_view'][:session['read_bytes']])
            print("file read step")
            print(result) #for debugging
            session['step'] = update_file_read_step
            return STATE_URING_WAIT_READ
    def update_file_read_step():
        print("file UPDATE read step")
        session['offset'] += session['read_bytes'] if session.get('read_bytes') else 0
        if session['read_bytes'] == 0:
            return STATE_URING_READ_DONE
        elif session['read_bytes'] < 0:
            return STATE_URING_ERROR
        else:
            print(f"file UPDATE read step {session['offset']} read bytes {session['read_bytes']}")
            submission_result = sclerotix_native.py_uring_submit_read(session['fd_file'].fileno(), session['user_id'],buf_view, session['offset'], 1)
            if submission_result != 1:
                print("Can't submit exiting")
                return STATE_URING_ERROR
            session['step']= file_read_step
            return STATE_URING_PARTIAL_READ    
    session={}
    session['type'] = SESSION_TYPE_URING
    session['path']= path
    session['callback']= callback
    session['parent_fd']=parent_fd
    session["queued"] = False
    try:
        fd_file = open(path,"r")
        buf =bytearray(1024)
        buf_view= memoryview(buf)
        buf_size=1024
        session['user_id'] = monotonic_int

        session['offset'] = 0
        submission_result = sclerotix_native.py_uring_submit_read(fd_file.fileno(), session['user_id'],buf_view, 0,1)
        session['buf_view']= buf_view
        session['fd_file'] = fd_file
        if submission_result != 1:
            print("Can't submit exiting")
            fd_file.close()
            return STATE_URING_ERROR
        sessions[monotonic_int] = session
        session['step']= update_file_read_step
        session['file_read_step'] = file_read_step
        session['update_file_read_step'] = update_file_read_step
        return STATE_URING_WAIT_READ
    except:
        print("some error with opening file")
        if 'fd_file' in locals():
            fd_file.close()
        return STATE_URING_ERROR


    


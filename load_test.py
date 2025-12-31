import socket
import threading
import time
import os

HOST = "127.0.0.1"
PORT = 8080
NUM_THREADS = 2
CONNECTIONS_PER_THREAD = 10000
DURATION = 1.0  # seconds
OUTPUT_FILE = "results.txt"

REQUEST = b"GET / HTTP/1.1\r\nHost: localhost\r\nConnection: keep-alive\r\n\r\n"

lock = threading.Lock()
success_count = 0
results = []


def connection_worker(thread_id):
    global success_count
    connections = []

    # Step 1: Create 2000 connections
    for i in range(CONNECTIONS_PER_THREAD):
        try:
            sock = socket.create_connection((HOST, PORT))
            sock.settimeout(0.5)
            connections.append(sock)
        except Exception:
            with lock:
                results.append(f"Thread {thread_id} Conn {i}: CONNECT_FAIL")

    # Step 2: Send requests for 1 second
    end_time = time.time() + DURATION
    while time.time() < end_time:
        for i, sock in enumerate(connections):
            try:
                sock.sendall(REQUEST)
                data = sock.recv(1024)
                with lock:
                    if b"200 OK" in data:
                        results.append(f"Thread {thread_id} Conn {i}: SUCCESS")
                        success_count += 1
                    else:
                        results.append(f"Thread {thread_id} Conn {i}: FAIL")
            except Exception:
                with lock:
                    results.append(f"Thread {thread_id} Conn {i}: TIMEOUT")

    # Step 3: Close all connections
    for sock in connections:
        try:
            sock.close()
        except Exception:
            print("Can not close properly\n")
            pass


def main():
    print(f"Starting {NUM_THREADS} threads, each with {CONNECTIONS_PER_THREAD} connections...")
    threads = []
    for i in range(NUM_THREADS):
        t = threading.Thread(target=connection_worker, args=(i,))
        t.start()
        threads.append(t)

    for t in threads:
        t.join()

    print(f"Total successful responses: {success_count}")
    if os.path.exists(OUTPUT_FILE):
        try:
            os.remove(OUTPUT_FILE)
            print(f"File '{OUTPUT_FILE}' deleted successfully.")
        except PermissionError:
            print(f"Permission denied: Could not delete '{OUTPUT_FILE}'.")
        except Exception as e:
            print(f"An error occurred while deleting the file: {e}")
    else:
        print(f"File '{OUTPUT_FILE}' does not exist.")

    with open(OUTPUT_FILE, "w") as f:
        for line in results:
            f.write(line + "\n")

    print(f"✅ Done. Results saved to {OUTPUT_FILE}")


if __name__ == "__main__":
    main()
# ⚡ High-Performance C++ HTTP/1.1 Server

A lightweight, high-speed HTTP/1.1 server implemented in **modern C++**.  
Designed for **massive concurrency** using **epoll** and **non-blocking I/O**, this server can handle **10,000+ concurrent connections**  
and serve **100,000+ requests per second** on a modern PC.

---

## 📘 Overview

This project is a fully asynchronous web server written in C++ using only Linux system calls — no external HTTP libraries or frameworks. A website with **homepage, registration, login** and **upload file**

It’s ideal for:
- Understanding high-performance I/O design (epoll, non-blocking sockets)
- Benchmarking lightweight servers

---

## 🧩 Features

✅ HTTP/1.1 support
✅ Persistent connections (`keep-alive`)
✅ Preloaded static files (fast memory-based access)
✅ Custom login authentication with headers
✅ Multi-threaded event loop
✅ Zero-copy file sending via `sendfile()`
✅ Upload files thourgh `multipart/data-form`

---
# 📘 API Summary Table

| **Method** | **Endpoint** | **Headers / Field data-form** | **Description** | **Response** |
|-------------|---------------|----------------------|-----------------|---------------|
| `GET` | `/` | – | Returns homepage (`index.html`) | `200 OK` or `404 Not Found` |
| `GET` | `/about.html` | – | Returns About page | `200 OK` or `404 Not Found` |
| `GET` | `/login.html` | – | Returns login page | `200 OK` or `404 Not Found` |
| `GET` | `/register.html` | – | Returns registration page | `200 OK` or `404 Not Found` |
| `POST` | `/register` | `Username`, `Password` | Registers a new user and saves credentials to `users.txt` | `200 OK`, `400 Bad Request`, or `409 Conflict` |
| `POST` | `/login` | `Username`, `Password` | Authenticates an existing user from `users.txt` | `200 OK`, `401 Unauthorized`, or `400 Bad Request` |
| `POST` | `/upload` | `file1, file2 ,... See the result below` | Api to upload file, see the result at `/bin/uploads/` | `200 OK` 

---

# ⚙️ Example Usage

| **Action** | **Command / Example** |
|-------------|----------------------|
| Register user | `curl -X POST http://localhost:8080/register -H "Username: admin" -H "Password: 12345"` |
| Login user | `curl -X POST http://localhost:8080/login -H "Username: admin" -H "Password: 12345"` |
| Access homepage | `curl http://localhost:8080/` |
| Open login page | Visit `http://localhost:8080/login.html` in browser |
| Upload files | Post file in **Postman like bellow**

---
## 🚀 How to Build and Run

```bash
# Clone or copy the project
cd your_project_directory

# Create and enter the build folder
mkdir build && cd build

# Configure the project using CMake
cmake ..

# Build using all available CPU cores
make -j$(nproc)

# Run the server executable
./bin/DTL
```

---
## 📈 Stress test
![Evidence 1](evidences/stress_test.png)
![Evidence 2](evidences/stress_test_2.png)
![Evidence 3](evidences/evidence_1.png)

---
## 🧭 How to test
1. Start the server **./bin/DTL**
2. Navigate **http://localhost:8080**
3. You can also test endpoints using curl **curl -v http://localhost:8080/login.html**
4. To perform a stress test **python3 load_test.py**
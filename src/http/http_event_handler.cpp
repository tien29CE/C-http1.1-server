#include "http_event_handler.h"
#include "worker_thread.h"
#include "cmn_types.h"
#include "utils.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <cstring>
#include <iostream>
#include <fstream> 
#include <signal.h>
#include <algorithm>
#include <unordered_map>

#define MAX_BUFFER_SIZE 1u << 13

namespace fs = std::filesystem;

namespace
{
namespace Internal
{
    // Trim helper
    static inline std::string trim(const std::string &s) {
        auto start = s.find_first_not_of(" \r\n\t");
        auto end = s.find_last_not_of(" \r\n\t");
        return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
    }

    // Parse headers from a part
    std::unordered_map<std::string, std::string> parseHeaders(std::istream &stream) {
        std::unordered_map<std::string, std::string> headers;
        std::string line;
        while (std::getline(stream, line) && line != "\r" && !line.empty()) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            auto colonPos = line.find(':');
            if (colonPos != std::string::npos) {
                std::string key = trim(line.substr(0, colonPos));
                std::string value = trim(line.substr(colonPos + 1));
                headers[key] = value;
            }
        }
        return headers;
    }
}
}

HttpEventHandler::HttpEventHandler(int fd_, const std::string root)
    : CmnEventHandler()
    , m_fd(fd_)
    , m_fileFd(-1)
    , m_fileOffset(0)
    , m_fileSize(0)
    , m_keepAlive(true)
    , m_isMultipart(false)
{
    this->m_rbuf.reserve(MAX_BUFFER_SIZE);
    this->m_wbuf.reserve(MAX_BUFFER_SIZE);

    this->_preloadFiles(root);
}

std::string HttpEventHandler::_guessMime(const std::string &path)
{
    if (path.ends_with(".html") || path.ends_with(".htm")) return "text/html; charset=utf-8";
    if (path.ends_with(".css")) return "text/css";
    if (path.ends_with(".js")) return "application/javascript";
    if (path.ends_with(".png")) return "image/png";
    if (path.ends_with(".jpg") || path.ends_with(".jpeg")) return "image/jpeg";
    if (path.ends_with(".gif")) return "image/gif";
    if (path.ends_with(".svg")) return "image/svg+xml";
    return "application/octet-stream";
}

void HttpEventHandler::_preloadFiles(const std::string &root)
{
    for (auto &p : fs::recursive_directory_iterator(root)) {
        if (!p.is_regular_file()) {
            continue;
        }
        std::string rel = fs::relative(p.path(), root).generic_string();
        std::string key = "/" + rel;
        int fd = open(p.path().c_str(), O_RDONLY | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }
        struct stat st{};
        if (fstat(fd, &st) < 0) {
            close(fd);
            continue;
        }
        FileEntry fe{fd, st.st_size, this->_guessMime(p.path().string())};
        this->m_fileTable[key] = fe;
    }
}

void HttpEventHandler::onEventCome(uint32_t in_event)
{
    if (in_event & FD_READY_TO_BE_READ) {
        if (!this->readRequest()) {
            return;
        }

        auto [method, path, rc] = parseRequest();
        if ( rc ) {
            this->handleRequest(method, path);
        }
    }

    if (in_event & FD_READY_TO_BE_WRITTEN) {
        this->writeResponse();
    }
}

bool HttpEventHandler::readRequest() {
    char buf[MAX_BUFFER_SIZE];
    while (true) {
        ssize_t n = ::read(this->m_fd, buf, sizeof(buf));
        if (n > 0) {
            this->m_rbuf.insert(this->m_rbuf.end(), buf, buf + n);
        } else if (n == 0) {
            return false;  // connection closed
        } else if (Utils::getLastErrorCode() == EWOULDBLOCK || Utils::getLastErrorCode() == EAGAIN) {
            break; // no more data for now
        } else {
            this->m_rbuf.clear();
            return false;
        }
    }

    // Check if request is complete
    std::string s(this->m_rbuf.begin(), this->m_rbuf.end());
    size_t hdr_end = s.find("\r\n\r\n");
    if (hdr_end == std::string::npos)
        return false; // not complete yet, wait for more

    size_t content_length = 0;
    size_t pos = s.find("Content-Length:");
    if (pos != std::string::npos) {
        size_t end = s.find("\r\n", pos);
        std::string len_str = s.substr(pos + 15, end - (pos + 15));
        len_str.erase(0, len_str.find_first_not_of(" \t"));
        content_length = std::stoi(len_str);
    }

    if (s.size() < hdr_end + 4 + content_length)
        return false; // still not complete

    // We now have a full request; parse it
    return true;
}

std::tuple<std::string, std::string, bool> HttpEventHandler::parseRequest() {
    std::string s(this->m_rbuf.begin(), this->m_rbuf.end());

    size_t hdr_end = s.find("\r\n\r\n");
    if (hdr_end == std::string::npos) {
        return {"", "", false};
    }

    size_t line_end = s.find("\r\n");
    if (line_end == std::string::npos) {
        return {"", "", false};
    }

    std::string req_line = s.substr(0, line_end);
    size_t sp1 = req_line.find(' ');
    size_t sp2 = req_line.find(' ', sp1 + 1);
    if (sp1 == std::string::npos || sp2 == std::string::npos) {
        return {"", "", false};
    }

    std::string method = req_line.substr(0, sp1);
    std::string path = req_line.substr(sp1 + 1, sp2 - sp1 - 1);

    // --- Parse this->m_headers ---
    this->m_headers.clear();
    size_t pos = line_end + 2;
    while (true) {
        size_t next = s.find("\r\n", pos);
        if (next == std::string::npos || next > hdr_end) {
            break;
        }
        std::string line = s.substr(pos, next - pos);
        pos = next + 2;
        if (line.empty()) {
            break;
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 1);
            key.erase(key.find_last_not_of(" \t\r\n") + 1);
            val.erase(0, val.find_first_not_of(" \t"));
            this->m_headers[key] = val;
        }
    }

    // --- Extract body (after \r\n\r\n) ---
    if (hdr_end + 4 < s.size()) {
        this->m_body = s.substr(hdr_end + 4);
    }

    // Connection header
    auto it = this->m_headers.find("Connection");
    if (it != this->m_headers.end() && it->second.find("close") != std::string::npos)
        this->m_keepAlive = false;

    // Multipart header
    it = this->m_headers.find("Content-Type");
    if (it != this->m_headers.end() && it->second.find("multipart/form-data") != std::string::npos) {
        this->m_isMultipart = true;

        std::string contentType = it->second;
        size_t pos = contentType.find("boundary=");
        if (pos != std::string::npos) {
            this->m_boundary = contentType.substr(pos + 9);
        }
    }

    this->m_rbuf.clear();
    return {method, path, true};
}


void HttpEventHandler::handleRequest(const std::string &method, const std::string &path)
{
    if (path == "/login" && method == "POST") {
        std::string username = this->m_headers["Username"];
        std::string password = this->m_headers["Password"];

        if (this->_checkCredentials(username, password)) {
            this->m_wbuf = "HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: keep-alive\r\n\r\n";
        } else {
            this->m_wbuf = "HTTP/1.1 401 Unauthorized\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        }
        return;
    }

    if (path == "/register" && method == "POST") {
        std::string username = this->m_headers["Username"];
        std::string password = this->m_headers["Password"];

        if (_userExists(username)) {
            this->m_wbuf = "HTTP/1.1 409 Conflict\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
        } else {
            this->_addUser(username, password);
            this->m_wbuf = "HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: keep-alive\r\n\r\n";
        }
        return;
    }

    if (path == "/upload" && method == "POST") {
        return;
    }

    // Normal static file serving for other paths
    this->_serveStaticFile(path);
}

bool HttpEventHandler::_checkCredentials(const std::string &user, const std::string &pass)
{
    std::ifstream file("users.txt");
    std::string line;
    while (std::getline(file, line)) {
        auto pos = line.find(',');
        if (pos != std::string::npos) {
            if (line.substr(0, pos) == user && line.substr(pos + 1) == pass)
                return true;
        }
    }
    return false;
}

bool HttpEventHandler::_userExists(const std::string &user)
{
    std::ifstream file("users.txt");
    std::string line;
    while (std::getline(file, line)) {
        if (line.rfind(user + ",", 0) == 0)
            return true;
    }
    return false;
}

void HttpEventHandler::_addUser(const std::string &user, const std::string &pass)
{
    std::ofstream file("users.txt", std::ios::app);
    file << user << "," << pass << "\n";
}

std::string HttpEventHandler::_extractFormValue(const std::string &body, const std::string &key)
{
    std::string pattern = key + "=";
    size_t pos = body.find(pattern);
    if (pos == std::string::npos) return "";
    pos += pattern.size();
    size_t end = body.find('&', pos);
    std::string value = (end == std::string::npos) ? body.substr(pos) : body.substr(pos, end - pos);
    std::replace(value.begin(), value.end(), '+', ' '); // decode spaces
    return value;
}

void HttpEventHandler::_serveStaticFile(const std::string &path)
{
    std::string p = (path == "/" ? "/index.html" : path);
    if (p.find("..") != std::string::npos) {
        m_wbuf = "HTTP/1.1 403 Forbidden\r\nContent-Length:0\r\nConnection: close\r\n\r\n";
        m_keepAlive = false;
        return;
    }

    FileEntry fe;
    {
        auto it = this->m_fileTable.find(p);
        fe = (it != this->m_fileTable.end()) ? it->second : FileEntry{-1, 0, ""};
    }

    if (fe.fd != -1) {
        // File found, prepare 200 OK response
        char hdr[512];
        int n = snprintf(hdr, sizeof(hdr),
                         "HTTP/1.1 200 OK\r\n"
                         "Content-Length: %lld\r\n"
                         "Content-Type: %s\r\n"
                         "Connection: %s\r\n\r\n",
                         (long long)fe.size, fe.content_type.c_str(),
                         this->m_keepAlive ? "keep-alive" : "close");

        this->m_wbuf.assign(hdr, hdr + n);
        this->m_fileFd = fe.fd;
        this->m_fileOffset = 0;
        this->m_fileSize = fe.size;
    } else {
        // File not found
        std::string body = "<h1>404 Not Found</h1>";
        char hdr[256];
        int n = snprintf(hdr, sizeof(hdr),
                         "HTTP/1.1 404 Not Found\r\n"
                         "Content-Length: %zu\r\n"
                         "Content-Type: text/html\r\n"
                         "Connection: %s\r\n\r\n",
                         body.size(),
                         m_keepAlive ? "keep-alive" : "close");
        this->m_wbuf.assign(hdr, hdr + n);
        this->m_wbuf += body;
        this->m_fileFd = -1;
    }
}

bool HttpEventHandler::writeResponse()
{
    if (this->m_isMultipart) {
        this->_handleUpload();
    }

    if (!this->m_wbuf.empty()) {
        ssize_t n = write(this->m_fd, this->m_wbuf.c_str(), this->m_wbuf.size());
        if (n > 0) {
            this->m_wbuf.erase(0, n);
        }
        else if (n < 0 && Utils::getLastErrorCode() != EAGAIN && Utils::getLastErrorCode() != EWOULDBLOCK) {
            return false;
        }
    }

    if (this->m_fileFd >= 0 && this->m_wbuf.empty()) {
        while (this->m_fileOffset < this->m_fileSize) {
            ssize_t s = sendfile(this->m_fd, this->m_fileFd, &(this->m_fileOffset), this->m_fileSize - this->m_fileOffset);
            if (s <= 0) {
                if (s < 0 && (Utils::getLastErrorCode() == EAGAIN || Utils::getLastErrorCode() == EWOULDBLOCK)) {
                    break;
                }
                return false;
            }
        }
        if (this->m_fileOffset >= this->m_fileSize) {
            this->m_fileFd = -1;
        }
    }

    this->m_body.clear();

    return true;
}

void HttpEventHandler::_handleUpload()
{
    int file_count = 0;
    std::string html_msg;

    size_t pos = 0;
    size_t end;

    std::string delimiter = "--" + this->m_boundary;

    while ((end = this->m_body.find(delimiter, pos))!= std::string::npos) {
        end += delimiter.size();
        // Check for closing boundary
        if (this->m_body.compare(end, 2, "--") == 0) break;

        // Skip CRLF
        if (this->m_body.compare(end, 2, "\r\n") == 0) end += 2;

        // Extract until next boundary
        size_t next = this->m_body.find(delimiter, end);
        if (next == std::string::npos) break;

        std::string partData = this->m_body.substr(end, next - end);

        // Parse headers and content
        std::istringstream partStream(partData);    
        auto headers = Internal::parseHeaders(partStream);

        // Remaining is content
        std::string content((std::istreambuf_iterator<char>(partStream)),
                            std::istreambuf_iterator<char>());
        // Remove trailing CRLF
        if (content.size() >= 2 && content.substr(content.size() - 2) == "\r\n") {
            content.erase(content.size() - 2);
        }
        pos = next;

        // Check if this is a file
        size_t fn_pos = headers["Content-Disposition"].find("filename=\"");
        if (fn_pos != std::string::npos) {
            fn_pos += 10;
            size_t fn_end = headers["Content-Disposition"].find("\"", fn_pos);
            std::string filename = headers["Content-Disposition"].substr(fn_pos, fn_end - fn_pos);

            if (!filename.empty()) {
                if (!fs::exists("uploads")) {
                    fs::create_directory("uploads");
                }
                std::string filepath = "uploads/" + filename;
                std::ofstream ofs(filepath, std::ios::binary);
                ofs.write(content.data(), content.size());
                ofs.close();

                file_count++;
                html_msg += "<li>Saved file: <b>" + filename + "</b> (" + std::to_string(content.size()) + " bytes)</li>";
            }
        }
    }

    // Build response
    std::string html = "<h1>Upload Success</h1><ul>" + html_msg + "</ul>";
    if (file_count == 0)
        html = "<h1>No files uploaded</h1>";

    char header[256];
    int len = snprintf(header, sizeof(header),
                    "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",
                    html.size());
    this->m_wbuf.assign(header, header + len);
    this->m_wbuf += html;

    this->m_keepAlive = false;

    this->m_boundary.clear();
    this->m_isMultipart = false;
}
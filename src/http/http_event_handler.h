#pragma once
#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "cmn_event_handler.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <filesystem>

struct FileEntry {
    int fd;
    off_t size;
    std::string content_type;
};

class HttpEventHandler : public CmnEventHandler
{
public:
    explicit HttpEventHandler(int fd, const std::string root);

    bool readRequest();
    std::tuple<std::string, std::string, bool> parseRequest();
    void handleRequest(const std::string &method, const std::string &path);
    bool writeResponse();

    bool isKeepAlive() const { return m_keepAlive; }
    int getFd() const { return m_fd; }

    void onEventCome(uint32_t in_event);

protected:
    bool _checkCredentials(const std::string &user, const std::string &pass);
    bool _userExists(const std::string &user);
    void _addUser(const std::string &user, const std::string &pass);
    std::string _extractFormValue(const std::string &body, const std::string &key);
    void _serveStaticFile(const std::string &path);
    void _handleUpload();

private:
    int                 m_fd;
    std::vector<char>   m_rbuf;
    std::string         m_wbuf;
    int                 m_fileFd;
    off_t               m_fileOffset;
    off_t               m_fileSize;
    bool                m_keepAlive;
    std::string         m_body;
    bool                m_isMultipart;
    std::string         m_boundary;

    std::unordered_map<std::string, std::string> m_headers;

    std::unordered_map<std::string, FileEntry> m_fileTable;

    void _preloadFiles(const std::string &root);

    std::string _guessMime(const std::string &path);
};

#endif
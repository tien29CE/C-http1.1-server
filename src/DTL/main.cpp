#include "http_server.h"
#include <iostream>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

int main(int argc, char **argv) {
    int port = 8080;
    std::string root = "./www";
    if (argc >= 2) port = atoi(argv[1]);
    if (argc >= 3) root = argv[2];
    if (!fs::exists(root)) {
        fs::create_directory(root);
        try {
            fs::copy("../www/", "./www/", std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing);
        } catch (const std::filesystem::filesystem_error& e) {
            std::cerr << "Error copying directory: " << e.what() << std::endl;
        }
    }

    HttpServer server= HttpServer(port, root);
    server.run();
    return 0;
}
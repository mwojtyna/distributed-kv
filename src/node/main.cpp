#include "decoding.hpp"

#include <spdlog/spdlog.h>

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>

static constexpr size_t BUF_SIZE = 1024;

int main(int argc, char* argv[]) {
    const char* port = "6700";
    if (argc == 2) {
        port = argv[1];
    }

    spdlog::set_level(spdlog::level::level_enum::debug);

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    hints.ai_flags = AI_PASSIVE;
    addrinfo* addrinfo;
    if (int status; (status = getaddrinfo("localhost", port, &hints, &addrinfo)) != 0) {
        spdlog::error("Failed to setup socket address: {}", gai_strerror(status));
        return 1;
    }

    const int listen_sock_fd = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock_fd == -1) {
        spdlog::error("Failed to create socket: {}", strerror(errno));
        return 1;
    }
    spdlog::debug("Socket created");

    if (bind(listen_sock_fd, addrinfo->ai_addr, addrinfo->ai_addrlen) == -1) {
        spdlog::error("Failed to bind address to socket: {}", strerror(errno));
        return 1;
    }
    spdlog::debug("Bound address to socket: localhost:{}", port);
    freeaddrinfo(addrinfo);

    if (listen(listen_sock_fd, 1) == -1) {
        spdlog::error("Failed to start listening for connections on socket: {}", strerror(errno));
        return 1;
    }
    spdlog::info("Listening for connections...");

    sockaddr_in fromaddr{};
    socklen_t addrlen = sizeof fromaddr;
    char stringaddr[16]; // 16 = 3 digits * 4 octets + 3 dot separators + \0
    int conn_sock_fd;
    if ((conn_sock_fd = accept(listen_sock_fd, (sockaddr*)&fromaddr, &addrlen)) == -1) {
        inet_ntop(AF_INET, &fromaddr.sin_addr, stringaddr, sizeof(stringaddr));
        spdlog::error("Failed to accept connection from {}: ", stringaddr, strerror(errno));
        return 1;
    }
    inet_ntop(AF_INET, &fromaddr.sin_addr, stringaddr, sizeof(stringaddr));
    spdlog::debug("Accepted connection from {}:{}", stringaddr, fromaddr.sin_port);

    uint8_t buf[BUF_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(conn_sock_fd, &buf, BUF_SIZE)) > 0) {
        spdlog::debug("Read {} bytes from {}", bytes_read, stringaddr);
    }

    if (bytes_read == -1) {
        spdlog::error("Error while reading from socket: {}", strerror(errno));
        return 1;
    }

    close(conn_sock_fd);
    close(listen_sock_fd);

    return 0;
}

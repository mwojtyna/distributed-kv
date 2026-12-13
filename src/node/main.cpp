#include <spdlog/spdlog.h>

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <string.h>

static constexpr size_t BUF_SIZE = 1024;

int main(int argc, char* argv[]) {
    const char* port = "6700";
    if (argc == 2) {
        port = argv[1];
    }

    spdlog::set_level(spdlog::level::level_enum::debug);

    addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    hints.ai_flags = AI_PASSIVE;
    addrinfo* addrinfo;
    if (int status; (status = getaddrinfo("localhost", port, &hints, &addrinfo)) != 0) {
        spdlog::error("Failed to setup socket address: {}", gai_strerror(status));
        return 1;
    }

    const int sock_fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock_fd == -1) {
        spdlog::error("Failed to create socket: {}", strerror(errno));
        return 1;
    }
    spdlog::debug("Socket created");

    if (bind(sock_fd, addrinfo->ai_addr, addrinfo->ai_addrlen) == -1) {
        spdlog::error("Failed to bind address to socket: {}", strerror(errno));
        return 1;
    }
    spdlog::debug("Bound address to socket: localhost:{}", port);
    freeaddrinfo(addrinfo);

    uint8_t buf[BUF_SIZE];
    ssize_t bytes_read;
    sockaddr fromaddr = {};
    socklen_t addrlen = sizeof fromaddr;
    while ((bytes_read = recvfrom(sock_fd, &buf, BUF_SIZE, 0, &fromaddr, &addrlen)) > 0) {
        char stringaddr[16]; // 16 = 3 digits * 4 octets + 3 dot separators + \0
        inet_ntop(AF_INET, fromaddr.sa_data, stringaddr, sizeof(stringaddr));
        spdlog::debug("Read {} bytes from {}", bytes_read, stringaddr);
    }

    if (bytes_read == -1) {
        spdlog::error("Error while reading from socket: {}", strerror(errno));
        return 1;
    }

    return 0;
}

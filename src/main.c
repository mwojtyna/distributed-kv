#include "log.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <string.h>

static const char* PORT = "6700";
static constexpr size_t BUF_SIZE = 1024;

int main(int argc, const char* argv[]) {
    struct addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    hints.ai_flags = AI_PASSIVE;
    struct addrinfo* addrinfo;
    int status;
    if ((status = getaddrinfo("localhost", PORT, &hints, &addrinfo)) != 0) {
        log_error("Failed to setup socket address: %s", gai_strerror(status));
        return 1;
    }

    const int sock_fd = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock_fd == -1) {
        log_error("Failed to create socket: %s", strerror(errno));
        return 1;
    }
    log_debug("Socket created");

    if (bind(sock_fd, addrinfo->ai_addr, addrinfo->ai_addrlen) == -1) {
        log_error("Failed to bind address to socket: %s", strerror(errno));
        return 1;
    }
    log_debug("Bound address to socket: localhost:%s", PORT);
    freeaddrinfo(addrinfo);

    uint8_t buf[BUF_SIZE];
    ssize_t bytes_read;
    struct sockaddr fromaddr = {};
    socklen_t addrlen = sizeof fromaddr;
    while ((bytes_read = recvfrom(sock_fd, &buf, BUF_SIZE, 0, &fromaddr, &addrlen)) > 0) {
        char stringaddr[16]; // 16 = 3 digits * 4 octets + 3 dot separators + \0
        inet_ntop(AF_INET, fromaddr.sa_data, stringaddr, sizeof(stringaddr));
        log_debug("Read %d bytes from %s", bytes_read, stringaddr);
    }

    if (bytes_read == -1) {
        log_error("Error while reading from socket: %s", strerror(errno));
        return 1;
    }

    return 0;
}

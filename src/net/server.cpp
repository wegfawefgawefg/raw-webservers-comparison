#include "net/server.hpp"

#include "http/request.hpp"
#include "http/response.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>

#include <iostream>
#include <stdexcept>
#include <string>

namespace net {
namespace {

std::string read_request(int fd) {
  std::string raw;
  raw.reserve(4096);

  char buffer[1024]{};
  while (raw.find("\r\n\r\n") == std::string::npos && raw.size() < 16384) {
    const ssize_t count = ::recv(fd, buffer, sizeof(buffer), 0);
    if (count <= 0) {
      break;
    }
    raw.append(buffer, static_cast<std::size_t>(count));
  }

  return raw;
}

void send_all(int fd, std::string_view data) {
  while (!data.empty()) {
    const ssize_t sent = ::send(fd, data.data(), data.size(), MSG_NOSIGNAL);
    if (sent <= 0) {
      return;
    }
    data.remove_prefix(static_cast<std::size_t>(sent));
  }
}

void serve_client(Fd client, const http::Router& router) {
  const std::string raw = read_request(client.get());
  const auto request = http::parse_request(raw);
  const http::Response response = request
      ? router.dispatch(*request)
      : http::json(400, http::json_object({{"error", "bad_request"}}));

  send_all(client.get(), http::serialize_response(response));
}

}  // namespace

Fd make_server(std::string_view host, int port) {
  Fd server(::socket(AF_INET, SOCK_STREAM, 0));
  if (!server) {
    throw std::runtime_error(std::string("socket failed: ") + std::strerror(errno));
  }

  int yes = 1;
  if (::setsockopt(server.get(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0) {
    throw std::runtime_error(std::string("setsockopt failed: ") + std::strerror(errno));
  }

  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(static_cast<uint16_t>(port));
  if (::inet_pton(AF_INET, std::string(host).c_str(), &address.sin_addr) != 1) {
    throw std::runtime_error("invalid IPv4 host: " + std::string(host));
  }

  if (::bind(server.get(), reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
    throw std::runtime_error(std::string("bind failed: ") + std::strerror(errno));
  }

  if (::listen(server.get(), 64) < 0) {
    throw std::runtime_error(std::string("listen failed: ") + std::strerror(errno));
  }

  return server;
}

void serve_forever(Fd server, const http::Router& router, std::atomic_bool& running) {
  while (running) {
    pollfd server_poll{
        .fd = server.get(),
        .events = POLLIN,
        .revents = 0,
    };
    const int poll_result = ::poll(&server_poll, 1, 200);
    if (poll_result < 0) {
      if (errno == EINTR) {
        continue;
      }
      std::cerr << "poll failed: " << std::strerror(errno) << '\n';
      continue;
    }
    if (poll_result == 0 || (server_poll.revents & POLLIN) == 0) {
      continue;
    }

    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    Fd client(::accept(server.get(), reinterpret_cast<sockaddr*>(&client_addr), &client_len));
    if (!client) {
      if (errno == EINTR) {
        continue;
      }
      std::cerr << "accept failed: " << std::strerror(errno) << '\n';
      continue;
    }
    serve_client(std::move(client), router);
  }
}

}  // namespace net

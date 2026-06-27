#pragma once

#include "http/router.hpp"
#include "net/fd.hpp"

#include <atomic>
#include <string_view>

namespace net {

Fd make_server(std::string_view host, int port);
void serve_forever(Fd server, const http::Router& router, std::atomic_bool& running);

}  // namespace net

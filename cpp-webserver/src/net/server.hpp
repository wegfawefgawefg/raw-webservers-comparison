#pragma once

#include "net/fd.hpp"

#include <atomic>
#include <string_view>

namespace net {

Fd make_server(std::string_view host, int port);
void serve_forever(Fd server, std::atomic_bool& running);

}  // namespace net

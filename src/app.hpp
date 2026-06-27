#pragma once

#include "http/request.hpp"
#include "http/response.hpp"

http::Response handle_request(const http::Request& request);

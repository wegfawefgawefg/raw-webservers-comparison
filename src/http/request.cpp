#include "http/request.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <utility>

namespace http {
namespace {

std::string trim(std::string value) {
  auto is_space = [](unsigned char c) { return std::isspace(c); };
  value.erase(value.begin(), std::find_if(value.begin(), value.end(), [&](char c) { return !is_space(c); }));
  value.erase(std::find_if(value.rbegin(), value.rend(), [&](char c) { return !is_space(c); }).base(), value.end());
  return value;
}

int hex_value(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

std::string url_decode(std::string_view input) {
  std::string out;
  out.reserve(input.size());

  for (std::size_t i = 0; i < input.size(); ++i) {
    if (input[i] == '+') {
      out.push_back(' ');
    } else if (input[i] == '%' && i + 2 < input.size()) {
      const int high = hex_value(input[i + 1]);
      const int low = hex_value(input[i + 2]);
      if (high >= 0 && low >= 0) {
        out.push_back(static_cast<char>(high * 16 + low));
        i += 2;
      } else {
        out.push_back(input[i]);
      }
    } else {
      out.push_back(input[i]);
    }
  }

  return out;
}

std::map<std::string, std::string> parse_query(std::string_view query) {
  std::map<std::string, std::string> params;
  std::size_t start = 0;

  while (start <= query.size()) {
    const auto end = query.find('&', start);
    const auto pair = query.substr(start, end == std::string_view::npos ? query.size() - start : end - start);
    if (!pair.empty()) {
      const auto equals = pair.find('=');
      const auto key = pair.substr(0, equals);
      const auto value = equals == std::string_view::npos ? std::string_view{} : pair.substr(equals + 1);
      params[url_decode(key)] = url_decode(value);
    }
    if (end == std::string_view::npos) {
      break;
    }
    start = end + 1;
  }

  return params;
}

std::pair<std::string, std::map<std::string, std::string>> split_target(std::string_view target) {
  const auto question = target.find('?');
  if (question == std::string_view::npos) {
    return {std::string(target), {}};
  }
  return {
      std::string(target.substr(0, question)),
      parse_query(target.substr(question + 1)),
  };
}

}  // namespace

std::optional<Request> parse_request(std::string_view raw) {
  const auto first_line_end = raw.find("\r\n");
  if (first_line_end == std::string_view::npos) {
    return std::nullopt;
  }

  std::istringstream first_line(std::string(raw.substr(0, first_line_end)));
  Request request;
  std::string version;
  first_line >> request.method >> request.target >> version;
  if (request.method.empty() || request.target.empty() || version.rfind("HTTP/", 0) != 0) {
    return std::nullopt;
  }

  auto [path, query] = split_target(request.target);
  request.path = std::move(path);
  request.query = std::move(query);

  std::size_t cursor = first_line_end + 2;
  while (cursor < raw.size()) {
    const auto end = raw.find("\r\n", cursor);
    if (end == std::string_view::npos || end == cursor) {
      break;
    }

    const auto line = raw.substr(cursor, end - cursor);
    const auto colon = line.find(':');
    if (colon != std::string_view::npos) {
      std::string key(line.substr(0, colon));
      std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });
      request.headers[key] = trim(std::string(line.substr(colon + 1)));
    }
    cursor = end + 2;
  }

  return request;
}

}  // namespace http

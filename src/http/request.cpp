#include "http/request.hpp"

namespace http {
namespace {

std::string url_decode(std::string_view input) {
  std::string out;
  out.reserve(input.size());

  for (char c : input) {
    if (c == '+') {
      out.push_back(' ');
    } else {
      out.push_back(c);
    }
  }

  return out;
}

std::string parse_name_query(std::string_view query) {
  constexpr std::string_view prefix = "name=";
  if (query.rfind(prefix, 0) == 0) {
    return url_decode(query.substr(prefix.size()));
  }
  return {};
}

Request split_target(std::string_view target) {
  const auto question = target.find('?');
  if (question == std::string_view::npos) {
    return {
        .method = "GET",
        .target = std::string(target),
        .path = std::string(target),
        .name = {},
    };
  }

  return {
      .method = "GET",
      .target = std::string(target),
      .path = std::string(target.substr(0, question)),
      .name = parse_name_query(target.substr(question + 1)),
  };
}

}  // namespace

Request parse_request(std::string_view raw) {
  Request request;
  const auto first_line_end = raw.find("\r\n");
  if (first_line_end == std::string_view::npos) {
    return request;
  }

  const std::string_view first_line = raw.substr(0, first_line_end);
  const auto first_space = first_line.find(' ');
  if (first_space == std::string_view::npos) {
    return request;
  }

  const std::string_view rest = first_line.substr(first_space + 1);
  const auto second_space = rest.find(' ');
  if (second_space == std::string_view::npos) {
    return request;
  }

  request = split_target(rest.substr(0, second_space));
  request.method = std::string(first_line.substr(0, first_space));
  return request;
}

}  // namespace http

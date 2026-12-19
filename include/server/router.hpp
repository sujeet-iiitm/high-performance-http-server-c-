#pragma once
#include <boost/beast/http.hpp>
#include <string>

namespace hp {
namespace http = boost::beast::http;

using request_t  = http::request<http::string_body>;
using response_t = http::response<http::string_body>;

// Builds a plain-text response that closes the connection afterwards.
response_t make_text_response(http::status status, unsigned version, std::string body);

// Pure function: request in, response out. No sockets, easy to unit test.
response_t route(const request_t& req);
}  // namespace hp
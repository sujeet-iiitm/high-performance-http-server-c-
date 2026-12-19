#include "server/router.hpp"

#include <ctime>
#include <utility>

namespace hp {

response_t make_text_response(http::status status, unsigned version, std::string body) {
    response_t res{status, version};
    res.set(http::field::server, "hp-http-server/0.1");
    res.set(http::field::content_type, "text/plain");
    res.keep_alive(false);
    res.body() = std::move(body);
    res.prepare_payload();
    return res;
}

namespace {
response_t method_not_allowed(const request_t& req, const char* allowed) {
    auto res = make_text_response(http::status::method_not_allowed, req.version(),
                                  "405 Method Not Allowed\n");
    res.set(http::field::allow, allowed);
    return res;
}
}  // namespace

response_t route(const request_t& req) {
    const auto target = req.target();

    if (target == "/") {
        if (req.method() != http::verb::get) return method_not_allowed(req, "GET");
        return make_text_response(http::status::ok, req.version(),
                                  "Hello from the C++ HTTP server\n");
    }
    if (target == "/health") {
        if (req.method() != http::verb::get) return method_not_allowed(req, "GET");
        return make_text_response(http::status::ok, req.version(), "OK\n");
    }
    if (target == "/time") {
        if (req.method() != http::verb::get) return method_not_allowed(req, "GET");
        return make_text_response(http::status::ok, req.version(),
                                  std::to_string(std::time(nullptr)) + "\n");
    }
    if (target == "/echo") {
        if (req.method() != http::verb::post) return method_not_allowed(req, "POST");
        return make_text_response(http::status::ok, req.version(), req.body());
    }
    return make_text_response(http::status::not_found, req.version(), "404 Not Found\n");
}

}  // namespace hp
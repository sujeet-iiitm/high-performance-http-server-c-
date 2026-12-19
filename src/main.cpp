#include <boost/asio.hpp>
#include <boost/beast.hpp>

#include <iostream>
#include <string>
#include <utility>

namespace asio  = boost::asio;
namespace beast = boost::beast;
namespace http  = beast::http;
using tcp = asio::ip::tcp;

using request_t  = http::request<http::string_body>;
using response_t = http::response<http::string_body>;

// Builds a plain-text response. Connection is closed after each response
// (keep_alive(false)) so a single-threaded server isn't stuck on idle browsers.
response_t make_text_response(http::status status, unsigned version, std::string body) {
    response_t res{status, version};
    res.set(http::field::server, "hp-http-server/0.1");
    res.set(http::field::content_type, "text/plain");
    res.keep_alive(false);
    res.body() = std::move(body);
    res.prepare_payload();  // sets Content-Length from body size
    return res;
}

// Pure function: request in, response out. No socket knowledge -> easy to unit test later.
response_t route(const request_t& req) {
    if (req.method() != http::verb::get) {
        auto res = make_text_response(http::status::method_not_allowed, req.version(),
                                      "405 Method Not Allowed\n");
        res.set(http::field::allow, "GET");
        return res;
    }
    if (req.target() == "/") {
        return make_text_response(http::status::ok, req.version(),
                                  "Hello from the C++ HTTP server\n");
    }
    if (req.target() == "/health") {
        return make_text_response(http::status::ok, req.version(), "OK\n");
    }
    return make_text_response(http::status::not_found, req.version(), "404 Not Found\n");
}

// Owns the socket for the lifetime of one client connection.
// The socket is moved in, so it is closed automatically (RAII) when this function returns.
void handle_session(tcp::socket socket) {
    beast::error_code ec;
    beast::flat_buffer buffer;  // holds bytes read from the socket but not yet parsed
    request_t req;

    http::read(socket, buffer, req, ec);  // blocks until a full request arrives or an error occurs

    if (ec == http::error::end_of_stream) {
        return;  // client connected and closed without sending anything
    }
    if (ec) {
        std::cerr << "[read error] " << ec.message() << '\n';
        auto res = make_text_response(http::status::bad_request, 11, "400 Bad Request\n");
        http::write(socket, res, ec);  // best effort; client may already be gone
    } else {
        std::cout << req.method_string() << ' ' << req.target() << '\n';
        auto res = route(req);
        http::write(socket, res, ec);
        if (ec) std::cerr << "[write error] " << ec.message() << '\n';
    }

    socket.shutdown(tcp::socket::shutdown_send, ec);  // polite TCP close; ignore errors
}

int main(int argc, char* argv[]) {
    try {
        const auto port = static_cast<unsigned short>(argc > 1 ? std::stoi(argv[1]) : 8080);

        asio::io_context ioc;  // Asio's gateway to the OS I/O facilities
        tcp::acceptor acceptor{ioc, {tcp::v4(), port}};  // socket + bind + listen
        std::cout << "Listening on port " << port << std::endl;

        for (;;) {
            tcp::socket socket{ioc};
            beast::error_code ec;
            acceptor.accept(socket, ec);  // blocks until a client connects
            if (ec) {
                std::cerr << "[accept error] " << ec.message() << '\n';
                continue;
            }
            handle_session(std::move(socket));
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << '\n';
        return 1;
    }
}
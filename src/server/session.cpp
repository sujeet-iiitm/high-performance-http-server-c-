#include "server/session.hpp"

#include "server/router.hpp"

#include <boost/beast.hpp>

#include <cstdint>
#include <iostream>

namespace hp {
namespace beast = boost::beast;
using tcp = boost::asio::ip::tcp;

namespace {
constexpr std::uint64_t kMaxBodyBytes   = 1024;  // small on purpose, easy to test
constexpr std::uint32_t kMaxHeaderBytes = 8 * 1024;

bool is_http_error(const beast::error_code& ec) {
    static const auto& cat = http::make_error_code(http::error::bad_method).category();
    return ec.category() == cat;
}

void send_error(tcp::socket& socket, http::status status, const std::string& body) {
    beast::error_code ec;
    auto res = make_text_response(status, 11, body);
    http::write(socket, res, ec);  // best effort
}
}  // namespace

void handle_session(tcp::socket socket) {
    beast::error_code ec;
    beast::flat_buffer buffer;

    http::request_parser<http::string_body> parser;
    parser.body_limit(kMaxBodyBytes);
    parser.header_limit(kMaxHeaderBytes);

    http::read(socket, buffer, parser, ec);

    if (ec) {
        if (ec == http::error::end_of_stream) return;
        if (ec == http::error::partial_message) {
            std::cerr << "[client closed mid-request]\n";
            return;
        }
        if (ec == http::error::body_limit) {
            std::cerr << "[413] body exceeds " << kMaxBodyBytes << " bytes\n";
            send_error(socket, http::status::payload_too_large, "413 Content Too Large\n");
        } else if (ec == http::error::header_limit) {
            std::cerr << "[431] headers too large\n";
            send_error(socket, http::status::request_header_fields_too_large,
                       "431 Request Header Fields Too Large\n");
        } else if (is_http_error(ec)) {
            std::cerr << "[400] " << ec.message() << '\n';
            send_error(socket, http::status::bad_request, "400 Bad Request\n");
        } else {
            std::cerr << "[connection error] " << ec.message() << '\n';
            return;  // nobody to answer
        }
    } else {
        request_t req = parser.release();
        auto res = route(req);
        // Request log line: method, target, status code sent
        std::cout << req.method_string() << ' ' << req.target() << " -> "
                  << res.result_int() << '\n';
        http::write(socket, res, ec);
        if (ec) std::cerr << "[write error] " << ec.message() << '\n';
    }

    socket.shutdown(tcp::socket::shutdown_send, ec);
}

}  // namespace hp
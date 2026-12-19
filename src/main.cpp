#include "server/session.hpp"

#include <boost/asio.hpp>

#include <iostream>
#include <string>

namespace asio = boost::asio;
using tcp = asio::ip::tcp;

int main(int argc, char* argv[]) {
    try {
        const auto port = static_cast<unsigned short>(argc > 1 ? std::stoi(argv[1]) : 8080);

        asio::io_context ioc;
        tcp::acceptor acceptor{ioc, {tcp::v4(), port}};
        std::cout << "Listening on port " << port << std::endl;

        for (;;) {
            tcp::socket socket{ioc};
            boost::system::error_code ec;
            acceptor.accept(socket, ec);
            if (ec) {
                std::cerr << "[accept error] " << ec.message() << '\n';
                continue;
            }
            hp::handle_session(std::move(socket));
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << '\n';
        return 1;
    }
}
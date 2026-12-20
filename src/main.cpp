#include "concurrency/worker_pool.hpp"
#include "server/router.hpp"
#include "server/session.hpp"

#include <boost/asio.hpp>
#include <boost/beast.hpp>

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace asio = boost::asio;
using tcp = asio::ip::tcp;

int main(int argc, char* argv[]) {
    try {
        const auto port = static_cast<unsigned short>(argc > 1 ? std::stoi(argv[1]) : 8080);
        const std::size_t workers =
            argc > 2 ? std::stoul(argv[2]) : std::max(1u, std::thread::hardware_concurrency());
        const std::size_t queue_capacity = argc > 3 ? std::stoul(argv[3]) : 64;

        asio::io_context ioc;
        tcp::acceptor acceptor{ioc, {tcp::v4(), port}};
        hp::WorkerPool pool(workers, queue_capacity);
        std::cout << "Listening on port " << port << " | workers=" << workers
                  << " | queue_capacity=" << queue_capacity << std::endl;

        for (;;) {
            // Socket lives on the heap so the (copyable) task can own it.
            auto socket = std::make_shared<tcp::socket>(ioc);
            boost::system::error_code ec;
            acceptor.accept(*socket, ec);
            if (ec) {
                std::cerr << "[accept error] " << ec.message() << '\n';
                continue;
            }

            const bool accepted = pool.submit([socket] {
                hp::handle_session(std::move(*socket));
            });

            if (!accepted) {
                // Queue full: backpressure. Reply 503 and close.
                auto res = hp::make_text_response(
                    boost::beast::http::status::service_unavailable, 11,
                    "503 Service Unavailable\n");
                boost::beast::http::write(*socket, res, ec);
                std::cerr << "[503] queue full, rejected client\n";
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << '\n';
        return 1;
    }
}
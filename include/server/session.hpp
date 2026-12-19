#pragma once
#include <boost/asio/ip/tcp.hpp>

namespace hp {
// Takes ownership of the socket. It is closed automatically when this returns.
void handle_session(boost::asio::ip::tcp::socket socket);
}  // namespace hp
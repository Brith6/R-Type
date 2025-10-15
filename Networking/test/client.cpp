#include <boost/asio.hpp>
#include <iostream>
#include <string>

class UDPClient {
public:
    UDPClient(boost::asio::io_context& io_context, const std::string& host, short port)
        : socket_(io_context, boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 0)),
          server_endpoint_(boost::asio::ip::address::from_string(host), port) {
        start_send();
    }

private:
    void start_send() {
        std::cout << "Entrez un message: ";
        std::getline(std::cin, message_);
        socket_.async_send_to(
            boost::asio::buffer(message_), server_endpoint_,
            [this](std::error_code ec, std::size_t) {
                if (!ec) {
                    start_receive();
                }
            });
    }

    void start_receive() {
        socket_.async_receive_from(
            boost::asio::buffer(recv_buffer_), server_endpoint_,
            [this](std::error_code ec, std::size_t bytes_recvd) {
                if (!ec && bytes_recvd > 0) {
                    std::cout << "Réponse: " << std::string(recv_buffer_.begin(), recv_buffer_.begin() + bytes_recvd) << std::endl;
                    start_send();
                }
            });
    }

    boost::asio::ip::udp::socket socket_;
    boost::asio::ip::udp::endpoint server_endpoint_;
    std::string message_;
    std::vector<char> recv_buffer_{std::vector<char>(1024)};
};

int main() {
    try {
        boost::asio::io_context io_context;
        UDPClient client(io_context, "127.0.0.1", 49659);
        io_context.run();
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
    return 0;
}

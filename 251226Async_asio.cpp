#include <asio.hpp>
#include <iostream>
#include <memory>
#include <vector>

using namespace std;
using asio::ip::tcp;

class Session;

vector<shared_ptr<Session>> m_userList;

class Session : public std::enable_shared_from_this<Session>
{
public:
    // user ip 추가.
    Session(tcp::socket socket, string userip)
        : m_Socket(std::move(socket)), m_ip(userip)
    {
    }

    void Start()
    {
        DoRead();
    }

private:
    void DoRead()
    {
        auto self = shared_from_this();
        m_Socket.async_read_some(
            asio::buffer(m_Data),
            [this, self](asio::error_code ec, std::size_t length)
            {
                if (!ec)
                {
                    for (const auto& value : m_userList)
                    {
                        value->DoWrite(m_Data, length, m_ip);
                    }
                    //DoWrite(length);
                }
                else
                {
                    // Client disconnected
                }
            }
        );
    }

    void DoWrite(const char* data, std::size_t length, const string& sender_ip)
    {
        auto self = shared_from_this();

        auto buffer = std::make_shared<std::string>(sender_ip + ": ");
        buffer->append(data, length);

        asio::async_write(
            m_Socket,
            asio::buffer(*buffer),
            [this, self, buffer](asio::error_code ec, std::size_t /*len*/)
            {
                if (!ec)
                {
                    DoRead(); // 계속 읽기
                }
            }
        
        );
    }

    tcp::socket m_Socket;
    char m_Data[1024]; 
    string m_ip;
};


class Server
{
public:
    Server(asio::io_context& io, uint16_t port)
        : m_Acceptor(io, tcp::endpoint(tcp::v4(), port))
    {
        DoAccept();
    }

private:
    void DoAccept()
    {
        m_Acceptor.async_accept(
            [this](asio::error_code ec, tcp::socket socket)
            {
                if (!ec)
                {
                    // ip 가져오기 및 userList에 저장해두기.
                    auto userip = socket.remote_endpoint().address().to_string();
                    auto temp = std::make_shared<Session>(std::move(socket), userip);
                    m_userList.push_back(temp);
                    temp->Start();
                }
                DoAccept(); // 계속 accept
            }
        );
    }

    tcp::acceptor m_Acceptor;
};


int main()
{
    try
    {
        asio::io_context io;
        Server server(io, 7777);

        std::cout << "[Async Echo] Server listening on port 7777...\n";
        io.run(); // 이벤트 루프 시작
    }
    catch (const std::exception& e)
    {
        std::cerr << "Fatal error: " << e.what() << "\n";
    }
}

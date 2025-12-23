#include "hello.h"
using namespace std;
class WindowsSocketClient {
private:
    SOCKET client_socket_ = INVALID_SOCKET;
    WSADATA wsa_data_;
    bool initialized_ = false;

public:
    WindowsSocketClient() {
        // 初始化 Winsock
        int result = WSAStartup(MAKEWORD(2, 2), &wsa_data_);
        if (result != 0) {
            std::cerr << "WSAStartup 失败，错误码: " << result << std::endl;
            return;
        }
        initialized_ = true;
        std::cout << "Winsock sucess" << std::endl;
    }

    ~WindowsSocketClient() {
        closeConnection();
        if (initialized_) {
            WSACleanup();
            std::cout << "Winsock 清理完成" << std::endl;
        }
    }

    // 连接到服务器
    bool connectToServer(const std::string& host, int port) {
        if (!initialized_) {
            std::cerr << "Winsock 未初始化" << std::endl;
            return false;
        }

        // 使用 getaddrinfo 解析主机名（支持IPv4和IPv6）
        struct addrinfo hints, *result = nullptr, *ptr = nullptr;
        
        ZeroMemory(&hints, sizeof(hints));
        hints.ai_family = AF_UNSPEC;        // IPv4 或 IPv6
        hints.ai_socktype = SOCK_STREAM;    // TCP
        hints.ai_protocol = IPPROTO_TCP;    // TCP 协议

        // 将端口转换为字符串
        std::string port_str = std::to_string(port);

        // 解析服务器地址和端口
        int addr_result = getaddrinfo(host.c_str(), port_str.c_str(), &hints, &result);
        if (addr_result != 0) {
            std::cerr << "getaddrinfo 失败，错误: " << addr_result << std::endl;
            return false;
        }

        // 尝试每个返回的地址直到成功
        for (ptr = result; ptr != nullptr; ptr = ptr->ai_next) {
            // 创建 socket
            client_socket_ = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
            if (client_socket_ == INVALID_SOCKET) {
                std::cerr << "socket 创建失败，错误: " << WSAGetLastError() << std::endl;
                continue;
            }

            // 设置发送和接收超时（可选）
            int timeout = 10000; // 10秒
            setsockopt(client_socket_, SOL_SOCKET, SO_RCVTIMEO, 
                      (const char*)&timeout, sizeof(timeout));
            setsockopt(client_socket_, SOL_SOCKET, SO_SNDTIMEO, 
                      (const char*)&timeout, sizeof(timeout));

            // 尝试连接
            std::cout << "正在连接到 " << host << ":" << port << "..." << std::endl;
            
            if (connect(client_socket_, ptr->ai_addr, (int)ptr->ai_addrlen) == SOCKET_ERROR) {
                std::cerr << "连接失败，错误: " << WSAGetLastError() << std::endl;
                closesocket(client_socket_);
                client_socket_ = INVALID_SOCKET;
                continue;
            }
            
            break; // 连接成功
        }

        freeaddrinfo(result);

        if (client_socket_ == INVALID_SOCKET) {
            std::cerr << "无法连接到服务器" << std::endl;
            return false;
        }

        // 获取连接信息
        char ip_str[INET6_ADDRSTRLEN];
        if (ptr->ai_family == AF_INET) {
            // IPv4
            struct sockaddr_in* ipv4 = (struct sockaddr_in*)ptr->ai_addr;
            inet_ntop(AF_INET, &(ipv4->sin_addr), ip_str, sizeof(ip_str));
            std::cout << "已连接到 IPv4 地址: " << ip_str << ":" << port << std::endl;
        } else {
            // IPv6
            struct sockaddr_in6* ipv6 = (struct sockaddr_in6*)ptr->ai_addr;
            inet_ntop(AF_INET6, &(ipv6->sin6_addr), ip_str, sizeof(ip_str));
            std::cout << "已连接到 IPv6 地址: " << ip_str << ":" << port << std::endl;
        }

        return true;
    }

    // 发送数据
    bool sendData(const std::string& data) {
        if (client_socket_ == INVALID_SOCKET) {
            std::cerr << "socket 无效" << std::endl;
            return false;
        }

        int bytes_sent = send(client_socket_, data.c_str(), (int)data.length(), 0);
        if (bytes_sent == SOCKET_ERROR) {
            std::cerr << "发送失败，错误: " << WSAGetLastError() << std::endl;
            return false;
        }

        std::cout << "已发送 " << bytes_sent << " 字节" << std::endl;
        return true;
    }

    // 接收数据
    std::string receiveData(int buffer_size = 4096) {
        if (client_socket_ == INVALID_SOCKET) {
            std::cerr << "socket 无效" << std::endl;
            return "";
        }

        char* buffer = new char[buffer_size];
        int bytes_received = recv(client_socket_, buffer, buffer_size - 1, 0);
        
        std::string result;
        
        if (bytes_received == SOCKET_ERROR) {
            int error = WSAGetLastError();
            if (error != WSAEWOULDBLOCK && error != WSAETIMEDOUT) {
                std::cerr << "接收失败，错误: " << error << std::endl;
            }
        } else if (bytes_received == 0) {
            std::cout << "连接已关闭" << std::endl;
        } else {
            buffer[bytes_received] = '\0';
            result = std::string(buffer, bytes_received);
            std::cout << "已接收 " << bytes_received << " 字节" << std::endl;
        }
        
        delete[] buffer;
        return result;
    }

    // 接收所有可用数据
    std::string receiveAllData() {
        std::string all_data;
        std::string chunk;
        
        do {
            chunk = receiveData();
            if (!chunk.empty()) {
                all_data += chunk;
            }
        } while (!chunk.empty());
        
        return all_data;
    }

    // 关闭连接
    void closeConnection() {
        if (client_socket_ != INVALID_SOCKET) {
            // 优雅关闭
            shutdown(client_socket_, SD_SEND);  // 停止发送
            closesocket(client_socket_);        // 关闭 socket
            client_socket_ = INVALID_SOCKET;
            std::cout << "连接已关闭" << std::endl;
        }
    }

    // 获取 socket 句柄
    SOCKET getSocket() const {
        return client_socket_;
    }
};

 int main()
 {
     SetConsoleOutputCP(65001);
    WindowsSocketClient a;
    a. connectToServer("192.168.48.129",10000);
    a.sendData("GET /index.html HTTP/1.1");
    std::this_thread::sleep_for(std::chrono::seconds(30));


}
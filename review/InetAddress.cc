#include "InetAddress.h"

#include <netdb.h>
#include <netinet/in.h>
#include "Endian.h"
#include <cstring>
#include <arpa/inet.h>
#include <cerrno>
#include <stdexcept>
#include <system_error>

using namespace muduo::net;
using namespace muduo::net::sockets;

InetAddress::InetAddress(uint16_t port, bool loopbackOnly)
{
    static_assert(offsetof(InetAddress, addr_) == 0, "addr_ offsetof 0");
    memset(&addr_, 0, sizeof addr_);

    addr_.sin_family = AF_INET;
    addr_.sin_port = hostToNetwork16(port);
    in_addr_t ip = loopbackOnly ? INADDR_LOOPBACK : INADDR_ANY;
    addr_.sin_addr.s_addr = hostToNetwork32(ip);
}

InetAddress::InetAddress(string ip, uint16_t port)
{
    memset(&addr_, 0, sizeof addr_);
    addr_.sin_family = AF_INET;
    addr_.sin_port = hostToNetwork16(port);
    int ret = inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr);

    if(ret == 0)
    {
        throw std::invalid_argument("inet_pton" + ip);
    }
    else if(ret < 0)
    {
        // 1.错误编号  2.翻译字典  3.出错位置备注（缺省参数）
        throw std::system_error(errno, std::generic_category(), "inet_pton failed");
        throw std::system_error(errno, std::generic_category());
    }
}

InetAddress::InetAddress(const struct sockaddr_in& addr)
    :addr_(addr_)
{}

sa_family_t InetAddress::family() const
{
    return addr_.sin_family;
}

string InetAddress::toIp() const
{
    char buf[INET_ADDRSTRLEN] = {0};
    const char* ret = inet_ntop(AF_INET, &addr_.sin_addr, buf, INET_ADDRSTRLEN);
    if(!ret)
    {
        throw std::system_error(errno, std::generic_category(), "inet_ntop failed");
    }

    return buf;
}

string InetAddress::toIpPort() const
{
    string ip = toIp();
    ip += ":";
    ip += std::to_string(networkToHost16(addr_.sin_port));
    return ip;
}

uint16_t InetAddress::port() const
{
    return networkToHost16(addr_.sin_port);
}

const struct sockaddr* InetAddress::getSockAddr() const
{
    return reinterpret_cast<const struct sockaddr*>(&addr_);
}

uint32_t InetAddress::ipv4NetEndian() const 
{
    return addr_.sin_addr.s_addr;
}

uint16_t InetAddress::portNetEndian() const
{
    return addr_.sin_port;
}
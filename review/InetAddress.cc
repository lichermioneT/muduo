#include "InetAddress.h"

#include <netdb.h>
#include <netinet/in.h>
#include "Endian.h"
#include <cstring>
#include <arpa/inet.h>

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
    inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr);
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
    inet_ntop(AF_INET, &addr_.sin_addr, buf, INET_ADDRSTRLEN);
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
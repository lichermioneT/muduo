#ifndef MUDUO_NET_INETADDRESS_H
#define MUDUO_NET_INETADDRESS_H


#include <netinet/in.h>
#include <string>

using std::string;

namespace muduo::net::sockets
{
    // 将sockaddr_in6转换为通用的地址
    // struct sockaddr_in6*---struct sockaddr*
    const struct sockaddr* sockaddr_cast(const struct sockaddr_in6* addr);
}

namespace muduo::net
{
    class InetAddress
    {
    public:
    
      explicit InetAddress(uint16_t port = 0, bool loopbackOnly = false);
      InetAddress(string ip, uint16_t port);
      explicit InetAddress(const struct sockaddr_in& addr);

      sa_family_t family() const;

      string toIp() const;

      string toIpPort() const;

      uint16_t port() const;

      const struct sockaddr* getSockAddr() const;

      uint32_t ipv4NetEndian() const;

      uint16_t portNetEndian() const { return addr_.sin_port; }

    private:
        struct sockaddr_in addr_;  
    };
}   // namespace muduo

#endif  // MUDUO_NET_INETADDRESS_H
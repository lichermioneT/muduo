#ifndef MUDUO_NET_INETADDRESS_H
#define MUDUO_NET_INETADDRESS_H

#include "muduo/base/copyable.h"
#include "muduo/base/StringPiece.h"

#include <netinet/in.h>

namespace muduo
{
  namespace net
  {
    namespace sockets
    {
      // 将sockaddr_in6转换为通用的地址
      // struct sockaddr_in6*---struct sockaddr*
      const struct sockaddr* sockaddr_cast(const struct sockaddr_in6* addr);
    }
    // 这个类只允许：拷贝和赋值。
    // 成员属性只是一个sockaddr_in/sockaddr_in6结构体
    // 整个类主要是：初始化socaddr_in, sockaddr_in6。然后得到AF_INT,IP,PORT信息
    class InetAddress : public muduo::copyable
    {
    public:
      // ######################构造函数
// 四个构造函数
      // 1.通过端口就行构造
      explicit InetAddress(uint16_t port = 0, bool loopbackOnly = false, bool ipv6 = false);

      // 2.通过ip+端口进行构造
      InetAddress(StringArg ip, uint16_t port, bool ipv6 = false);

      // 3.直接进行赋值 ipv4
      explicit InetAddress(const struct sockaddr_in& addr)
        : addr_(addr)  // c11初始化列表
      { }

      // 4.直接进行赋值 ipv6
      explicit InetAddress(const struct sockaddr_in6& addr)
        : addr6_(addr) // // c11初始化列表
      { }
      
      //########################ip和端口
// ip，端口，协议。
      // 返回协议，这是IPV4的协议
      sa_family_t family() const { return addr_.sin_family; }

      // 得到ip的字符串
      // 127.0.0.1
      string toIp() const;

      // 得到ip+port的字符串
      // [127.0.0.1]:8080
      string toIpPort() const;

      // 得到端口信息
      uint16_t port() const;
      
      // 套接字结构体
      // 这里是为了得到 整个ip地址，方便我们bind的时候直接得到。
      // 这里已经强转为通用结构体

// 得到通用地址
      const struct sockaddr* getSockAddr() const { return sockets::sockaddr_cast(&addr6_); }

      // 设置ipv6的地址
      void setSockAddrInet6(const struct sockaddr_in6& addr6) { addr6_ = addr6; }

// 网络字节序
      // ipv4的网络字节序
      uint32_t ipv4NetEndian() const;

      // port的网络字节序
      uint16_t portNetEndian() const { return addr_.sin_port; }

// 域名解析为ip地址
      // 将域名 将域名解析为 IPv4 地址。
      static bool resolve(StringArg hostname, InetAddress* result);

// ipv6的啥玩意
      // 这是关于ipv6的，暂时不管
      void setScopeId(uint32_t scope_id);

    private:
        // 只需要一个ipv4或者ipv6的地址
        // 二选择一
        union
        {
          struct sockaddr_in addr_;  //
          struct sockaddr_in6 addr6_;
        };
    };
  }  // namespace net
}  // namespace muduo

#endif  // MUDUO_NET_INETADDRESS_H
// 总结
// muduo::net
/*
  InetAddress的成员属性：
    1.struct sockaddr_in addr_
    1.struct sockaddr_in6 addr6_

  构造函数进行初始化就是为了初始化这个结构体
  结构体里面的数据主要是：协议，ip地址，port端口。
  然后封装一些方法能够得到这些属性
*/
// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)

#include "muduo/net/InetAddress.h"

#include "muduo/base/Logging.h"
#include "muduo/net/Endian.h"
#include "muduo/net/SocketsOps.h"

#include <netdb.h>
#include <netinet/in.h>

// INADDR_ANY use (type)value casting.
#pragma GCC diagnostic ignored "-Wold-style-cast"
static const in_addr_t kInaddrAny = INADDR_ANY;            // ip地址：0.0.0.0。  监听本机的任意网卡
static const in_addr_t kInaddrLoopback = INADDR_LOOPBACK;  // ip地址：127.0.0.1  不走数据链路层，只走本地环回
#pragma GCC diagnostic error "-Wold-style-cast"

using namespace muduo;
using namespace muduo::net;

// 静态断言：发生在编译链接期间
static_assert(sizeof(InetAddress) == sizeof(struct sockaddr_in6),"InetAddress is same size as sockaddr_in6");  // 静态断言ipv6地址的大小
static_assert(offsetof(sockaddr_in, sin_family) == 0, "sin_family offset 0");       // 静态ipv4断言协议
static_assert(offsetof(sockaddr_in6, sin6_family) == 0, "sin6_family offset 0");    // 静态ipv6断言协议
static_assert(offsetof(sockaddr_in, sin_port) == 2, "sin_port offset 2");           // 静态端口
static_assert(offsetof(sockaddr_in6, sin6_port) == 2, "sin6_port offset 2");        // 静态断言端口

InetAddress::InetAddress(uint16_t portArg, bool loopbackOnly, bool ipv6)
{
  static_assert(offsetof(InetAddress, addr6_) == 0, "addr6_ offset 0");  // 静态断言偏移量
  static_assert(offsetof(InetAddress, addr_) == 0, "addr_ offset 0");    // 静态断言偏移量

  if (ipv6)
  {
    memZero(&addr6_, sizeof addr6_);  // 全部字节置零
    addr6_.sin6_family = AF_INET6;    // 协议ipv6
    in6_addr ip = loopbackOnly ? in6addr_loopback : in6addr_any; // 本地环回还是任意地址
    addr6_.sin6_addr = ip;                                       // ip
    addr6_.sin6_port = sockets::hostToNetwork16(portArg);        // 端口
  }
  else // ipv4
  {
    memZero(&addr_, sizeof addr_); // 全部置零
    addr_.sin_family = AF_INET;    // ipv4协议
    in_addr_t ip = loopbackOnly ? kInaddrLoopback : kInaddrAny;  // 选择本地回环还是任意地址
    addr_.sin_addr.s_addr = sockets::hostToNetwork32(ip);        // ip地址转换成网络字节序
    addr_.sin_port = sockets::hostToNetwork16(portArg);          // port转成网络字节序
  }
}

InetAddress::InetAddress(StringArg ip, uint16_t portArg, bool ipv6)
{
  if (ipv6 || strchr(ip.c_str(), ':'))  // 这是关于ipv6的
  {
    memZero(&addr6_, sizeof addr6_);    // 置零
    sockets::fromIpPort(ip.c_str(), portArg, &addr6_); // inet_pton:将字符串ip转成数字
  }
  else
  {
    memZero(&addr_, sizeof addr_);      // 置零
    sockets::fromIpPort(ip.c_str(), portArg, &addr_); // inet_pton:将字符串ip转成数字
  }
}

string InetAddress::toIpPort() const
{
  char buf[64] = "";  // 定义缓冲区
  sockets::toIpPort(buf, sizeof buf, getSockAddr());  // 得到ip的点分进制和端口 inet_ntop(AF_INT,地址，缓冲区，缓冲区大小)
  return buf;   // 返回给用户
}

string InetAddress::toIp() const
{
  char buf[64] = "";   // 定义缓冲区
  sockets::toIp(buf, sizeof buf, getSockAddr());  // 得到ip的点分十进制
  return buf;  // 返回给用户
}

uint32_t InetAddress::ipv4NetEndian() const
{
  assert(family() == AF_INET);  // 确保ipv4
  return addr_.sin_addr.s_addr; // ipv4的网络字节序
}

uint16_t InetAddress::port() const
{
  return sockets::networkToHost16(portNetEndian());  // port主机字节序
}

// 主要作用是将主机名解析为 IPv4 地址，
// 并将解析结果保存到指定的 InetAddress 对象中。
  /*struct hostent
    {
        char*  h_name;       // 主机的正式名称
        char** h_aliases;    // 主机别名列表
        int    h_addrtype;   // 地址类型
        int    h_length;     // 单个地址的字节长度
        char** h_addr_list;  // IP 地址列表
    };
    #define h_addr h_addr_list[0]
  */

// 每一个线程独立一块空间
// 线程局部存储，每个线程拥有独立的64KB缓冲区
// 用于保存主机名、IP地址等解析结果数据
static __thread char t_resolveBuffer[64 * 1024];
bool InetAddress::resolve(StringArg hostname, InetAddress* out)
{
  assert(out != NULL);
  struct hostent hent;       // 定义结构体
  struct hostent* he = NULL; // 定义指针
  int herrno = 0;            // 定义错误码
  memZero(&hent, sizeof(hent)); // 结构体置零

  // 开始解析
  int ret = gethostbyname_r(hostname.c_str(), &hent, t_resolveBuffer, sizeof t_resolveBuffer, &he, &herrno);

  // 解析成功的条件
  if (ret == 0 && he != NULL)
  {
    assert(he->h_addrtype == AF_INET && he->h_length == sizeof(uint32_t));
    out->addr_.sin_addr = *reinterpret_cast<struct in_addr*>(he->h_addr);
    return true;
  }
  else
  {
    if (ret)
    {
      LOG_SYSERR << "InetAddress::resolve";
    }
    return false;
  }
}
// 主要作用是将主机名解析为 IPv4 地址，并将解析结果保存到指定的 InetAddress 对象中。

// ipv6相关的
void InetAddress::setScopeId(uint32_t scope_id)
{
  if (family() == AF_INET6)
  {
    addr6_.sin6_scope_id = scope_id;
  }
}
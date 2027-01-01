// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)

#include "muduo/net/SocketsOps.h"

#include "muduo/base/Logging.h"
#include "muduo/base/Types.h"
#include "muduo/net/Endian.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>    // snprintf
#include <sys/socket.h>
#include <sys/uio.h>  // readv
#include <unistd.h>

using namespace muduo;
using namespace muduo::net;

namespace
{
  typedef struct sockaddr SA;
  // using SA = strcut sockaddr;

  // Valgrind 调试工具的名称 启用针对 Valgrind 的兼容代码
  // No accept4  表示当前环境不支持或不使用 accept4()

  // 没有定义这两个宏，
  // 就需要fcntl函数进行控制网络文件描述符的属性
  // 
  #if VALGRIND || defined (NO_ACCEPT4)
    void setNonBlockAndCloseOnExec(int sockfd)
    {
      // non-block
      // 设置非阻塞
      int flags = ::fcntl(sockfd, F_GETFL, 0); // 1.获取文件描述符的标志位
      flags |= O_NONBLOCK;                     // 2.追加非阻塞
      int ret = ::fcntl(sockfd, F_SETFL, flags); // 3.写回新标志
      // FIXME check

      // close-on-exec
      // 设置执行时关闭
      flags = ::fcntl(sockfd, F_GETFD, 0);  // 1.读取当前的文件描述符标志
      flags |= FD_CLOEXEC;                  // 2.追加 close-on-exec 标志:有什么用：当当前进程调用 exec* 系列函数替换成新程序时，内核会自动关闭这个 sockfd，防止子进程意外继承父进程的网络连接或占着端口/fd 不放。
      ret = ::fcntl(sockfd, F_SETFD, flags);  // 3.写回新标志
      // FIXME check

      (void)ret;
    }
  #endif

}  // namespace

// 将const ipv6转换为通用的地址
// IPV6只读
const struct sockaddr* sockets::sockaddr_cast(const struct sockaddr_in6* addr)
{
  // 1.const struct sockaddr_in6* addr---const void*
  // 2.const void*---onst struct sockaddr*
  // 3.将const struct sockaddr_in6* addr 转换为通用的 const struct sockaddr*
  return static_cast<const struct sockaddr*>(implicit_cast<const void*>(addr));  // const void*---const struct sockaddr*
}

// 将非const ipv6转换为通用的地址
// ipv6的接口，有些接口将客户端的ip和port写到用户空间，需要提供一个非const版本
// IPV6可以读可写
struct sockaddr* sockets::sockaddr_cast(struct sockaddr_in6* addr)
{
  // 1.struct sockaddr_in6* addr---void*
  // 2.void*---struct sockaddr* 
  // 3.将struct sockaddr_in6* addr 转换为通用的 struct sockaddr*
  return static_cast<struct sockaddr*>(implicit_cast<void*>(addr)); 
}

// 将const ipv4转换为通用的地址
// IPV4只读
const struct sockaddr* sockets::sockaddr_cast(const struct sockaddr_in* addr)
{
  // 1.const struct sockaddr_in* addr---const void*
  // 2.const void*---const struct sockaddr*
  // 3.将const struct sockaddr_in* addr 转换为通用的 const struct sockaddr* 
  return static_cast<const struct sockaddr*>(implicit_cast<const void*>(addr));
}

// 将通用地址转换为ipv4
const struct sockaddr_in* sockets::sockaddr_in_cast(const struct sockaddr* addr)
{
  // 1.const struct sockaddr*---const void*
  // 2.const void*---const struct sockaddr_in* 
  // 将const struct sockaddr* 还原 const struct sockaddr_in*
  return static_cast<const struct sockaddr_in*>(implicit_cast<const void*>(addr));
}

// 将通用地址转换为ipv6
const struct sockaddr_in6* sockets::sockaddr_in6_cast(const struct sockaddr* addr)
{
  // 1.const struct sockaddr* addr--const void*
  // 2.const void*---const struct sockaddr_in6* 
  //  // 将const struct sockaddr* 还原 const struct sockaddr_in6*
  return static_cast<const struct sockaddr_in6*>(implicit_cast<const void*>(addr));
}

// 1.创建网络文件描述符
// 2.网络文件描述符的属性已经设置好了
// 3.明确是TCP协议
int sockets::createNonblockingOrDie(sa_family_t family) // 文件描述符创建失败直接退出
{
#if VALGRIND
  int sockfd = ::socket(family, SOCK_STREAM, IPPROTO_TCP);
  if (sockfd < 0)
  {
    LOG_SYSFATAL << "sockets::createNonblockingOrDie";
  }

  // 非阻塞和SOCK_CKOEXEC
  setNonBlockAndCloseOnExec(sockfd);

#else
  // 创建网络文件描述符：直接设置好流是协议，非阻塞，防止子进程占着，明确是TCP协议
  // socket创建网络文件描述符，可以直接在第二个参数设置网络文件描述符的属性，第三个参数明确设置为TCP协议
  // SOCK_CLOEXEC 的全称是 Socket Close On Exec，表示当进程成功执行 exec 系列函数时，自动关闭该文件描述符。
  // 三个宏：SOCK_STREAM, SOCK_NONBLOCK,SOCK_CLOEXEC
  int sockfd = ::socket(family, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, IPPROTO_TCP);
  if (sockfd < 0)
  {
    LOG_SYSFATAL << "sockets::createNonblockingOrDie";
  }
#endif
  return sockfd;
}

// bind:将网络文件描述符和网络地址进行bind
void sockets::bindOrDie(int sockfd, const struct sockaddr* addr) // socket和add绑定失败直接退出
{
    // 统一使用 IPv6 地址结构体的大小，兼容 IPv4 和 IPv6
    // 1. sockaddr_in  为 16 字节
    // 2. sockaddr_in6 为 28 字节
    // 3. InetAddress 使用联合体，拥有足够的存储空间
    // 4. Linux IPv4 bind 检查地址长度是否小于 16 字节
    // 5. 内核根据套接字协议族选择对应的绑定逻辑
  int ret = ::bind(sockfd, addr, static_cast<socklen_t>(sizeof(struct sockaddr_in6)));
  if (ret < 0)
  {
    LOG_SYSFATAL << "sockets::bindOrDie";
  }
}

// 网络文件描述符开始监听：全连接数量为5
void sockets::listenOrDie(int sockfd) // 不能监听直接退出
{
  int ret = ::listen(sockfd, SOMAXCONN); // 开始监听 SONAXCONN 5
  if (ret < 0)
  {
    LOG_SYSFATAL << "sockets::listenOrDie";
  }
}

// 接收新的链接到来
// 这行代码是在服务端接收一个新的客户端连接（connfd），
// 并在创建该连接套接字时原子地加上“非阻塞”和“执行时关闭”标志。
int sockets::accept(int sockfd, struct sockaddr_in6* addr)
{
  // 新链接的属性，
  socklen_t addrlen = static_cast<socklen_t>(sizeof *addr);
#if VALGRIND || defined (NO_ACCEPT4)
  int connfd = ::accept(sockfd, sockaddr_cast(addr), &addrlen);
  setNonBlockAndCloseOnExec(connfd);
#else
  // 得到新链接，同时设置文件描述符的属性
  int connfd = ::accept4(sockfd, sockaddr_cast(addr), &addrlen, SOCK_NONBLOCK | SOCK_CLOEXEC);
#endif
  if (connfd < 0)
  {
    int savedErrno = errno;
    LOG_SYSERR << "Socket::accept";
    switch (savedErrno)
    {
      case EAGAIN:
      case ECONNABORTED:
      case EINTR:
      case EPROTO: // ???
      case EPERM:
      case EMFILE: // per-process lmit of open file desctiptor ???
        // expected errors
        errno = savedErrno; // 保存错误码
        break;
      case EBADF:
      case EFAULT:
      case EINVAL:
      case ENFILE:
      case ENOBUFS:
      case ENOMEM:
      case ENOTSOCK:
      case EOPNOTSUPP:
        // unexpected errors
        LOG_FATAL << "unexpected error of ::accept " << savedErrno;
        break;
      default:
        LOG_FATAL << "unknown error of ::accept " << savedErrno;
        break;
    }
  }

  return connfd;
}

// 开始进行链接
int sockets::connect(int sockfd, const struct sockaddr* addr)
{
  return ::connect(sockfd, addr, static_cast<socklen_t>(sizeof(struct sockaddr_in6)));
}


// read
ssize_t sockets::read(int sockfd, void *buf, size_t count)
{
  return ::read(sockfd, buf, count);
}

// readv 分散读取
// struct iovec
// {
//     void*  iov_base; // 缓冲区起始地址
//     size_t iov_len;  // 缓冲区长度
// };
ssize_t sockets::readv(int sockfd, const struct iovec *iov, int iovcnt)
{
  return ::readv(sockfd, iov, iovcnt);
}

// write
ssize_t sockets::write(int sockfd, const void *buf, size_t count)
{
  return ::write(sockfd, buf, count);
}

// 关闭 文件描述符
void sockets::close(int sockfd)
{
  if (::close(sockfd) < 0)
  {
    LOG_SYSERR << "sockets::close";
  }
}

// 关闭写方向，但是任然保留读数据的功能。
// TCP是全双工的：可读可写
void sockets::shutdownWrite(int sockfd)
{
  if (::shutdown(sockfd, SHUT_WR) < 0)
  {
    LOG_SYSERR << "sockets::shutdownWrite";
  }
}

// 取出ip和port
// [127.0.0.1]:8080
void sockets::toIpPort(char* buf, size_t size, const struct sockaddr* addr)
{
  // ipv6
  if (addr->sa_family == AF_INET6)
  {
    buf[0] = '[';
    toIp(buf+1, size-1, addr);
    size_t end = ::strlen(buf);
    const struct sockaddr_in6* addr6 = sockaddr_in6_cast(addr);
    uint16_t port = sockets::networkToHost16(addr6->sin6_port);
    assert(size > end);
    snprintf(buf+end, size-end, "]:%u", port);
    return;
  }

  // ipv4
  toIp(buf, size, addr);
  size_t end = ::strlen(buf);
  const struct sockaddr_in* addr4 = sockaddr_in_cast(addr);
  uint16_t port = sockets::networkToHost16(addr4->sin_port);
  assert(size > end);
  snprintf(buf+end, size-end, ":%u", port); // 格式化
}

// 取出ip
// 127.0.0.1
void sockets::toIp(char* buf, size_t size, const struct sockaddr* addr)
{
  if (addr->sa_family == AF_INET)
  {
    assert(size >= INET_ADDRSTRLEN);
    const struct sockaddr_in* addr4 = sockaddr_in_cast(addr);
    ::inet_ntop(AF_INET, &addr4->sin_addr, buf, static_cast<socklen_t>(size));
  }
  else if (addr->sa_family == AF_INET6)
  {
    assert(size >= INET6_ADDRSTRLEN);
    const struct sockaddr_in6* addr6 = sockaddr_in6_cast(addr);
    ::inet_ntop(AF_INET6, &addr6->sin6_addr, buf, static_cast<socklen_t>(size));
  }
}

// 赋值addr
// 将ip，port赋值给addr
void sockets::fromIpPort(const char* ip, uint16_t port, struct sockaddr_in* addr)
{
  addr->sin_family = AF_INET;
  addr->sin_port = hostToNetwork16(port);
  if (::inet_pton(AF_INET, ip, &addr->sin_addr) <= 0)
  {
    LOG_SYSERR << "sockets::fromIpPort";
  }
}

// 赋值addr_
// 将ip,port赋值给addr
void sockets::fromIpPort(const char* ip, uint16_t port, struct sockaddr_in6* addr)
{
  addr->sin6_family = AF_INET6;
  addr->sin6_port = hostToNetwork16(port);
  if (::inet_pton(AF_INET6, ip, &addr->sin6_addr) <= 0)
  {
    LOG_SYSERR << "sockets::fromIpPort";
  }
}

// 非阻塞 connect 之后，epoll 通知 socket 可写，是否代表连接成功？
// 一句话概括：这段代码的作用是读取并清空（消费掉）socket 上挂起的异步/底层错误码，
// 调用失败时退化返回当前的 errno。
int sockets::getSocketError(int sockfd)
{
  int optval = 0;
  socklen_t optlen = static_cast<socklen_t>(sizeof optval);

  if (::getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &optval, &optlen) < 0)
  {
    return errno;
  }
  else
  {
    return optval;
  }
}

// 1.客户端不会显示的bind,如果想看自己的系统分配的端口信息
// 获取自己的ip和端口信息
struct sockaddr_in6 sockets::getLocalAddr(int sockfd)
{
  struct sockaddr_in6 localaddr;
  memZero(&localaddr, sizeof localaddr);
  socklen_t addrlen = static_cast<socklen_t>(sizeof localaddr);
  if (::getsockname(sockfd, sockaddr_cast(&localaddr), &addrlen) < 0)
  {
    LOG_SYSERR << "sockets::getLocalAddr";
  }
  return localaddr;
}

// 获取对方的ip和端口
struct sockaddr_in6 sockets::getPeerAddr(int sockfd)
{
  struct sockaddr_in6 peeraddr;
  memZero(&peeraddr, sizeof peeraddr);
  socklen_t addrlen = static_cast<socklen_t>(sizeof peeraddr);
  if (::getpeername(sockfd, sockaddr_cast(&peeraddr), &addrlen) < 0)
  {
    LOG_SYSERR << "sockets::getPeerAddr";
  }
  return peeraddr;
}

// 判断是否自连接
bool sockets::isSelfConnect(int sockfd)
{
  // 本地地址
  struct sockaddr_in6 localaddr = getLocalAddr(sockfd);

  // 对端地址
  struct sockaddr_in6 peeraddr = getPeerAddr(sockfd);

  // ipv4
  // 判断两端的地址是否相同
  if (localaddr.sin6_family == AF_INET) // ipv4
  {
    const struct sockaddr_in* laddr4 = reinterpret_cast<struct sockaddr_in*>(&localaddr);
    const struct sockaddr_in* raddr4 = reinterpret_cast<struct sockaddr_in*>(&peeraddr);
    return laddr4->sin_port == raddr4->sin_port
        && laddr4->sin_addr.s_addr == raddr4->sin_addr.s_addr;
  }
  else if (localaddr.sin6_family == AF_INET6) // ipv6
  {
    return localaddr.sin6_port == peeraddr.sin6_port
        && memcmp(&localaddr.sin6_addr, &peeraddr.sin6_addr, sizeof localaddr.sin6_addr) == 0;
  }
  else
  {
    return false;
  }
}
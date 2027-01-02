#include <errno.h>
#include <fcntl.h>
#include <stdio.h>    // snprintf
#include <sys/socket.h>
#include <sys/uio.h>  // readv
#include <unistd.h>
#include <cerrno>
#include <stdexcept>
#include <system_error>
#include "Endian.h"
#include "SocketsOps.h"
#include <cstring>

using namespace muduo;
using namespace muduo::net;
using namespace muduo::net::sockets;

namespace 
{
    using SA = struct sockaddr;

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
}

const struct sockaddr* sockets::sockaddr_cast(const struct sockaddr_in6* addr)
{
    return reinterpret_cast<const struct sockaddr*>(addr);
}

struct sockaddr* sockets::sockaddr_cast(struct sockaddr_in6* addr)
{

  return reinterpret_cast<struct sockaddr*>(addr);
}

const struct sockaddr* sockets::sockaddr_cast(const struct sockaddr_in* addr)
{
    return reinterpret_cast<const struct sockaddr*>(addr);
}

const struct sockaddr_in* sockets::sockaddr_in_cast(const struct sockaddr* addr)
{
    return reinterpret_cast<const struct sockaddr_in*>(addr);
}

const struct sockaddr_in6* sockets::sockaddr_in6_cast(const struct sockaddr* addr)
{
    return reinterpret_cast<const struct sockaddr_in6*>(addr);
}


int sockets::createNonblockingOrDie(sa_family_t family)
{
    // 1.这里创建的时候可以直接设置文件描述符的属性
    int sockfd = ::socket(family, SOCK_STREAM | SOCK_NONBLOCK |  SOCK_CLOEXEC, IPPROTO_TCP);

    if(sockfd == 1)
    {
        throw std::system_error(errno, std::generic_category(), "socket");
    }

    return sockfd;
}

void sockets::bindOrDie(int sockfd, const struct sockaddr* addr)
{
    int ret = ::bind(sockfd, addr, static_cast<socklen_t>(sizeof(struct sockaddr_in6)));
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "bind");
    }
}

void sockets::listenOrDie(int sockfd)
{
    int ret = ::listen(sockfd, 128);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "listen");
    }
}

int sockets::accept(int sockfd, struct sockaddr_in6* addr)
{
    socklen_t addrlen = static_cast<socklen_t>(sizeof addr);
    int connfd = ::accept4(sockfd, (struct sockaddr*)addr, &addrlen, SOCK_NONBLOCK | SOCK_CLOEXEC);
    if(connfd == -1)
    {
        throw std::system_error(errno, std::generic_category(), "accept4");
    }

    return connfd;
}

int sockets::connect(int sockfd, const struct sockaddr* addr)
{
    int ret = ::connect(sockfd, addr, static_cast<socklen_t>(sizeof addr));

    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "connect");
    }

    return ret;
}

ssize_t sockets::read(int sockfd, void *buf, size_t count)
{
    int ret = ::read(sockfd, buf, count);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "connect");
    }

    return ret;
}

ssize_t sockets::readv(int sockfd, const struct iovec *iov, int iovcnt)
{
    ssize_t ret = ::readv(sockfd, iov, iovcnt);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "readv");
    }

    return ret;
}

ssize_t sockets::write(int sockfd, const void *buf, size_t count)
{
    ssize_t ret = ::write(sockfd, buf, count);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "write");
    }

    return ret;
}

void sockets::close(int sockfd)
{
    int ret = ::close(sockfd);
    if(ret == -1)
    {
         throw std::system_error(errno, std::generic_category(), "close");
    }
}

void sockets::shutdownWrite(int sockfd)
{
    int ret = ::shutdown(sockfd, SHUT_WR);
    if(!ret)
    {
        throw std::system_error(errno, std::generic_category(), "shutdown");
    }
}

void sockets::shutdownRead(int sockfd)
{
    int ret = shutdown(sockfd, SHUT_RD);
    if(!ret)
    {
        throw std::system_error(errno, std::generic_category(), "shutdown");
    }
}

void sockets::toIp(char* buf, size_t size,const struct sockaddr* addr)
{
    const struct sockaddr_in* addr4 = reinterpret_cast<const struct sockaddr_in*>(addr);
    ::inet_ntop(AF_INET, &addr4->sin_addr, buf, static_cast<socklen_t>(size));
}

void sockets::toIpPort(char* buf, size_t size,const struct sockaddr* addr)
{
    buf[0] = '[';
    toIp(buf + 1, size - 1, addr);
    
    size_t end = strlen(buf);

    const struct sockaddr_in* addr4 = reinterpret_cast<const struct sockaddr_in*>(addr);
    uint16_t port = networkToHost16(addr4->sin_port);

    snprintf(buf + end, size - end, ":%u", port);
}

void sockets::fromIpPort(const char* ip, uint16_t port, struct sockaddr_in* addr)
{
    addr->sin_family = AF_INET;
    addr->sin_port = networkToHost16(port);
    ::inet_pton(AF_INET, ip, &addr->sin_addr);
}


int sockets::getSocketError(int sockfd)
{
    int opt = 0;
    socklen_t optlen = static_cast<socklen_t>(sizeof opt);

    int ret = getsockopt(sockfd, SOL_SOCKET, SO_ERROR, &opt, &optlen);

    return ret;
}


struct sockaddr_in sockets::getLocalAddr(int sockfd)
{
    struct sockaddr_in addr4;
    memset(&addr4, 0, sizeof addr4);

    socklen_t addrlen = static_cast<socklen_t>(sizeof addr4);

    int ret = ::getsockname(sockfd, (struct sockaddr*)(&addr4), &addrlen);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "getsockname");
    }

    return addr4;
}

struct sockaddr_in sockets::getPeerAddr(int sockfd)
{
    struct sockaddr_in addr4;
    memset(&addr4, 0, sizeof addr4);

    socklen_t addrlen = static_cast<socklen_t>(sizeof addr4);

    int ret = ::getpeername(sockfd, (struct sockaddr*)&addr4, &addrlen);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "getpeername");
    }

    return addr4;
}

// 判断是否自连接
bool sockets::isSelfConnect(int sockfd)
{
  // 本地地址
  struct sockaddr_in localaddr = getLocalAddr(sockfd);

  // 对端地址
  struct sockaddr_in peeraddr = getPeerAddr(sockfd);

  // ipv4
  // 判断两端的地址是否相同
  if (localaddr.sin_family == AF_INET) // ipv4
  {
    const struct sockaddr_in* laddr4 = reinterpret_cast<struct sockaddr_in*>(&localaddr);
    const struct sockaddr_in* raddr4 = reinterpret_cast<struct sockaddr_in*>(&peeraddr);

    return laddr4->sin_port == raddr4->sin_port && laddr4->sin_addr.s_addr == raddr4->sin_addr.s_addr;
  }
  else
  {
    return false;
  }
}
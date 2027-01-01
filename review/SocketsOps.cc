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
    int ret = bind(sockfd, addr, static_cast<socklen_t>(sizeof(struct sockaddr_in6)));
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "bind");
    }
}

void sockets::listenOrDie(int sockfd)
{
    int ret = listen(sockfd, 128);
    if(ret == -1)
    {
        throw std::system_error(errno, std::generic_category(), "listen");
    }
}




// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)
//
// This is an internal header file, you should not include this.

#ifndef MUDUO_NET_SOCKET_H
#define MUDUO_NET_SOCKET_H

#include "muduo/base/noncopyable.h"

struct tcp_info;

namespace muduo
{
  namespace net
  {
    class InetAddress;
    // 这个对象不能够进行拷贝和赋值。因为有文件描述符。
    class Socket : noncopyable
    {
    public:
      // 1.静止隐士类型转换
      explicit Socket(int sockfd)
        : sockfd_(sockfd)
      { }

      ~Socket();
      // 返回文件描述符
      int fd() const { return sockfd_; }

      // 看看能不能得到文件描述符的对应TCP的信息
      bool getTcpInfo(struct tcp_info*) const;

      // 把信息信息格式化到buf里面
      bool getTcpInfoString(char* buf, int len) const;

      // sockfd_和 addr_进行绑定
      void bindAddress(const InetAddress& localaddr);

      // sockfd_进行监听
      void listen();

      // 接收新的链接
      int accept(InetAddress* peeraddr);

      // 应该是关闭文件描述
      void shutdownWrite();

      // 功能函数设置TCP的功能
      // setsockopt函数的封装
      void setTcpNoDelay(bool on);

      void setReuseAddr(bool on);

      void setReusePort(bool on);

      void setKeepAlive(bool on);

    private:
      const int sockfd_;
    };

  }  // namespace net
}  // namespace muduo

#endif  // MUDUO_NET_SOCKET_H

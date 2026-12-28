// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)
//
// This is an internal header file, you should not include this.

#ifndef MUDUO_NET_SOCKETSOPS_H
#define MUDUO_NET_SOCKETSOPS_H

#include <arpa/inet.h>

namespace muduo
{
    namespace net
    {
        namespace sockets
        {
            // 创建一个网络文件描述符: 属性已经设置好了，明确是TCP协议
            // 这是监听的文件描述符

        // 1.创建
            int createNonblockingOrDie(sa_family_t family);
            
        // 2.服务端
            // 这是客户端进行链接！！！
            int  connect(int sockfd, const struct sockaddr* addr);
        
        // 2.服务端
            // 将网络通信的文件描述符和套接字地址bind
            void bindOrDie(int sockfd, const struct sockaddr* addr);

        // 2.服务端
            // 开始监听：全连接队列的长度是5
            void listenOrDie(int sockfd);

        // 2.服务端
            // 接收新的链接到来，并且设置新链接的文件描述符属性
            int  accept(int sockfd, struct sockaddr_in6* addr);
            
        // 3.数据传输
            // read/write数据 
            ssize_t read(int sockfd, void *buf, size_t count);
            ssize_t readv(int sockfd, const struct iovec *iov, int iovcnt);
            ssize_t write(int sockfd, const void *buf, size_t count);
            
        // 4.连接关闭
            // 关闭网络文件描述符
            void close(int sockfd);
        // 4.连接关闭
            // TCP全双工：这里关闭一方的写功能
            void shutdownWrite(int sockfd);

        // 5.地址转换
            // [127.0.0.1]:8080
            void toIpPort(char* buf, size_t size,const struct sockaddr* addr);

        // 5.地址转换
            // 127.0.0.1
            void toIp(char* buf, size_t size,const struct sockaddr* addr);

        // 5.地址转换
            // ip和port赋值给addr
            void fromIpPort(const char* ip, uint16_t port, struct sockaddr_in* addr);

        // 5.地址转换
            // ip和port赋值给addr6
            void fromIpPort(const char* ip, uint16_t port,struct sockaddr_in6* addr);

   
        // 6.五个地址转换函数
            // ipv4: const struct sockaddr_in* 转换为通用的 const struct sockaddr*
            const struct sockaddr* sockaddr_cast(const struct sockaddr_in* addr);

            // ipv6: const struct sockaddr_in6* 转换为通用的 const struct sockaddr*
            const struct sockaddr* sockaddr_cast(const struct sockaddr_in6* addr);

            // ipv6: 非const struct sockaddr_in6* 转换为通用的 非const struct sockaddr*
            struct sockaddr* sockaddr_cast(struct sockaddr_in6* addr);
            
            // 通用地址转成ipv4
            const struct sockaddr_in* sockaddr_in_cast(const struct sockaddr* addr);

            // 通用地址转成ipv6
            const struct sockaddr_in6* sockaddr_in6_cast(const struct sockaddr* addr);

        // 7.状态查询
            // 清除错误码
            int getSocketError(int sockfd);

        // 7.状态查询
            // 本地的套接字地址
            struct sockaddr_in6 getLocalAddr(int sockfd);
        
        // 7.状态查询
            // 对方的套接字地址
            struct sockaddr_in6 getPeerAddr(int sockfd);
        
        // 7.状态查询
            // 本地和对方的套接字地址的 ip和port和本地的是否一样的 // error
            // 判断是否自连接
            bool isSelfConnect(int sockfd);

        }  // namespace sockets
    }  // namespace net
}  // namespace muduo

#endif  // MUDUO_NET_SOCKETSOPS_H

// muduo::net::sockets
// 创建网络文件描述符，bind,listen,accept,connect. read/write等待。。。

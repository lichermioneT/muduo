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
      const int sockfd_;  // 文件描述符
    };

  }  // namespace net
}  // namespace muduo

#endif  // MUDUO_NET_SOCKET_H

/*
  主要是创建文件描述符那一套，然后就是功能函数设置一些功能
  这里面复用了SocketsOps里面的一些接口
*/

/*
struct tcp_info
{
    uint8_t tcpi_state;          // TCP连接状态
    uint8_t tcpi_ca_state;       // 拥塞控制状态
    uint8_t tcpi_retransmits;    // 当前连续超时重传计数
    uint8_t tcpi_probes;         // 未得到响应的探测次数
    uint8_t tcpi_backoff;        // 重传退避指数
    uint8_t tcpi_options;        // TCP选项

    uint8_t tcpi_snd_wscale : 4; // 发送窗口缩放因子
    uint8_t tcpi_rcv_wscale : 4; // 接收窗口缩放因子

    uint32_t tcpi_rto;           // 重传超时时间
    uint32_t tcpi_ato;           // 延迟确认定时参数

    uint32_t tcpi_snd_mss;       // 发送MSS
    uint32_t tcpi_rcv_mss;       // 接收MSS

    uint32_t tcpi_unacked;       // 尚未确认的数据段数
    uint32_t tcpi_sacked;        // SACK已确认的数据段数
    uint32_t tcpi_lost;          // 当前判定丢失的数据段数
    uint32_t tcpi_retrans;       // 当前在途重传数据段数
    uint32_t tcpi_fackets;       // FACK相关字段（历史字段）

    uint32_t tcpi_last_data_sent; // 距离上次发送数据的时间
    uint32_t tcpi_last_ack_sent;  // 历史字段
    uint32_t tcpi_last_data_recv; // 距离上次接收数据的时间
    uint32_t tcpi_last_ack_recv;  // 距离上次收到ACK的时间

    uint32_t tcpi_pmtu;          // 路径MTU
    uint32_t tcpi_rcv_ssthresh;  // 接收窗口相关阈值
    uint32_t tcpi_rtt;           // 平滑往返时间
    uint32_t tcpi_rttvar;        // RTT变化估计值

    uint32_t tcpi_snd_ssthresh;  // 慢启动阈值
    uint32_t tcpi_snd_cwnd;      // 发送拥塞窗口
    uint32_t tcpi_advmss;        // 通告MSS
    uint32_t tcpi_reordering;    // 乱序相关阈值

    uint32_t tcpi_rcv_rtt;       // 接收端RTT估计
    uint32_t tcpi_rcv_space;     // 接收缓冲区调节相关指标

    uint32_t tcpi_total_retrans; // 累计重传数据段数
};
*/
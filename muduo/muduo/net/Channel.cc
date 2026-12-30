// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)

#include "muduo/base/Logging.h"
#include "muduo/net/Channel.h"
#include "muduo/net/EventLoop.h"

#include <sstream>

#include <poll.h>

using namespace muduo;
using namespace muduo::net;

// POLLIN  普通数据可读     0x001
// POLLPRI 高优先级数据可读 0x002
// POLLOUT 可写            0x004
// POLLERR 错误            0x008
// POLLHUP 挂断            0x010
// POLLNVAL   文件描述符无效               0x020
// POLLRDHUP  对端关闭连接或关闭写方向     0x2000

// 定义事件类型
const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = POLLIN | POLLPRI;
const int Channel::kWriteEvent = POLLOUT;

// 事件的注册
/*
const int kNew = -1;     // 尚未注册
const int kAdded = 1;    // 已注册
const int kDeleted = 2;  // 已取消监听，仍在管理集合中
*/

// 构造函数
Channel::Channel(EventLoop* loop, int fd__)
  : loop_(loop),   // 所属的事件循环
    fd_(fd__),     // 关联的文件描述符
    events_(0),    // 暂时不关注任何事件
    revents_(0),   // 暂时没有就绪事件
    index_(-1),    // 尚未注册，初始状态
    logHup_(true), // 默认记录挂断日志
    tied_(false),  // 暂时没有绑定生命周期对象
    eventHandling_(false), // 当前没有处理事件
    addedToLoop_(false)    // 尚未加入事件循环管理
{}

// 析构函数
Channel::~Channel()
{
    // 1. 确保当前没有正在处理事件
    assert(!eventHandling_);

    // 2. 确保已经从事件循环中移除
    assert(!addedToLoop_);

    // 3. 如果在所属IO线程中，进一步检查Poller
    if (loop_->isInLoopThread())
    {
        assert(!loop_->hasChannel(this));
    }
}

// 声明周期管理
// 这里将一个 shared_ptr 赋值给 weak_ptr。
void Channel::tie(const std::shared_ptr<void>& obj)
{
  tie_ = obj;
  tied_ = true;
}

// 文件描述符的性质，更新到内核去
// 每当关注的事件发生变化时，都需要调用 update()。
void Channel::update()
{
  addedToLoop_ = true;        // 将当前Channel关注的事件同步给EventLoop
  loop_->updateChannel(this); // 最终由Poller更新底层IO多路复用的监听状态
}

// 调用前要求已停止, 必要时清理
void Channel::remove()
{
  assert(isNoneEvent()); // 停止关注所有事件
  addedToLoop_ = false;  // Channel将退出EventLoop管理
  loop_->removeChannel(this); // 通知Poller移除这个Channel的管理记录
}

void Channel::handleEvent(Timestamp receiveTime)
{
    // 临时强引用，保护关联对象的生命周期
    std::shared_ptr<void> guard;

    // 当前Channel是否绑定了需要保护的对象
    if (tied_)
    {
        // 尝试将弱引用提升为强引用
        guard = tie_.lock();

        // 对象仍然存活，允许处理事件
        if (guard)
        {
            handleEventWithGuard(receiveTime);
        }
    }
    else
    {
        // 未绑定对象，直接处理事件
        handleEventWithGuard(receiveTime);
    }
    // 函数结束后guard自动析构
}

// 真正的事件分发函数 handleEventWithGuard()
void Channel::handleEventWithGuard(Timestamp receiveTime)
{
  eventHandling_ = true;  // 正在处理事件

  LOG_TRACE << reventsToString(); // 打印日志

  if ((revents_ & POLLHUP) && !(revents_ & POLLIN)) // 处理挂断事件 POLLHUP
  {
    if (logHup_)
    {
      LOG_WARN << "fd = " << fd_ << " Channel::handle_event() POLLHUP";
    }

    if (closeCallback_) 
      closeCallback_();
  }

  // 处理无效文件描述符 POLLNVAL
  if (revents_ & POLLNVAL)
  {
    LOG_WARN << "fd = " << fd_ << " Channel::handle_event() POLLNVAL";
  }

  // 处理错误事件
  if (revents_ & (POLLERR | POLLNVAL))
  {
    if (errorCallback_) errorCallback_();
  }

  // 处理读事件
  if (revents_ & (POLLIN | POLLPRI | POLLRDHUP))
  {
    if (readCallback_) readCallback_(receiveTime);
  }

  // 处理写事件
  if (revents_ & POLLOUT)
  {
    if (writeCallback_) writeCallback_();
  }

  eventHandling_ = false; // 处理结束
}

// 格式化文件描述符的信息
string Channel::reventsToString() const
{
  return eventsToString(fd_, revents_);
}

// 格式化文件描述符的信息
string Channel::eventsToString() const
{
  return eventsToString(fd_, events_);
}

// 格式化文件描述符的信息
// 流式读取字符
string Channel::eventsToString(int fd, int ev)
{
  std::ostringstream oss;

  oss << fd << ": ";

  if (ev & POLLIN)
    oss << "IN ";

  if (ev & POLLPRI)
    oss << "PRI ";

  if (ev & POLLOUT)
    oss << "OUT ";

  if (ev & POLLHUP)
    oss << "HUP ";

  if (ev & POLLRDHUP)
    oss << "RDHUP ";

  if (ev & POLLERR)
    oss << "ERR ";

  if (ev & POLLNVAL)
    oss << "NVAL ";

  return oss.str();
}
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

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = POLLIN | POLLPRI;
const int Channel::kWriteEvent = POLLOUT;

// 构造函数
Channel::Channel(EventLoop* loop, int fd__)
  : loop_(loop),
    fd_(fd__),
    events_(0),
    revents_(0),
    index_(-1),
    logHup_(true),
    tied_(false),
    eventHandling_(false),
    addedToLoop_(false)
{}

// 析构函数
Channel::~Channel()
{
  assert(!eventHandling_);
  assert(!addedToLoop_);
  if (loop_->isInLoopThread())
  {
    assert(!loop_->hasChannel(this));
  }
}

void Channel::tie(const std::shared_ptr<void>& obj)
{
  tie_ = obj;
  tied_ = true;
}

// 文件描述符的性质，更新到内核去
void Channel::update()
{
  addedToLoop_ = true;    // 是否更新
  loop_->updateChannel(this); // 更新到内核
}

// 调用前要求已停止, 必要时清理
void Channel::remove()
{
  assert(isNoneEvent());
  addedToLoop_ = false;
  loop_->removeChannel(this);
}

// 最核心的事件分发函数 handleEvent()
void Channel::handleEvent(Timestamp receiveTime)
{
  std::shared_ptr<void> guard;
  if (tied_)
  {
    guard = tie_.lock();
    if (guard)
    {
      handleEventWithGuard(receiveTime);
    }
  }
  else
  {
    handleEventWithGuard(receiveTime);
  }
}

void Channel::handleEventWithGuard(Timestamp receiveTime)
{
  eventHandling_ = true;
  LOG_TRACE << reventsToString();
  if ((revents_ & POLLHUP) && !(revents_ & POLLIN))
  {
    if (logHup_)
    {
      LOG_WARN << "fd = " << fd_ << " Channel::handle_event() POLLHUP";
    }
    if (closeCallback_) closeCallback_();
  }

  if (revents_ & POLLNVAL)
  {
    LOG_WARN << "fd = " << fd_ << " Channel::handle_event() POLLNVAL";
  }

  if (revents_ & (POLLERR | POLLNVAL))
  {
    if (errorCallback_) errorCallback_();
  }
  if (revents_ & (POLLIN | POLLPRI | POLLRDHUP))
  {
    if (readCallback_) readCallback_(receiveTime);
  }
  if (revents_ & POLLOUT)
  {
    if (writeCallback_) writeCallback_();
  }
  eventHandling_ = false;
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
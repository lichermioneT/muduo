// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)
//
// This is a public header file, it must only include public header files.

#ifndef MUDUO_NET_EVENTLOOP_H
#define MUDUO_NET_EVENTLOOP_H

#include <atomic>
#include <functional>
#include <vector>

#include <boost/any.hpp>

#include "muduo/base/Mutex.h"
#include "muduo/base/CurrentThread.h"
#include "muduo/base/Timestamp.h"
#include "muduo/net/Callbacks.h"
#include "muduo/net/TimerId.h"

namespace muduo::net
{
    class Channel;
    class Poller;
    class TimerQueue;

    class EventLoop : noncopyable
    {
    public:
      typedef std::function<void()> Functor;
      // using Functor = std::function<void()>;

      // 构造函数
      EventLoop();

      // 析构函数 
      ~EventLoop();  // force out-line dtor, for std::unique_ptr members.

      // 事件循环检测
      // 1.等待事件
      // 2.处理事件
      // 3.执行任务
      void loop();

      // 
      void quit();

      Timestamp pollReturnTime() const { return pollReturnTime_; }

      int64_t iteration() const { return iteration_; }

      // 判断当前执行代码的线程，是否为EventLoop所属线程
      // 1.是立即执行 cb()
      // 2.不是将任务加入任务队列，交所属线程
      void runInLoop(Functor cb);

      // 第一，将任务加入队列。
      // 第二，根据需要唤醒 IO 线程。
      void queueInLoop(Functor cb);

      // 任务队列的大小
      size_t queueSize() const;

      TimerId runAt(Timestamp time, TimerCallback cb);

      TimerId runAfter(double delay, TimerCallback cb);

      TimerId runEvery(double interval, TimerCallback cb);

      void cancel(TimerId timerId);

      // 1往eventfd写一个数据，eventfd变的可读
      // 2正在等待的epoll_wait就可以返回了
      void wakeup();

      // 更新需要监听到的channel
      void updateChannel(Channel* channel);
      
      // 移除需要监听的的channel
      void removeChannel(Channel* channel);

      // 
      bool hasChannel(Channel* channel);

      // pid_t threadId() const { return threadId_; }
      void assertInLoopThread()
      {
        if (!isInLoopThread())
        {
          abortNotInLoopThread();
        }
      }

      // 判断当前执行代码的线程，是否为 EventLoop 所属线程。
      bool isInLoopThread() const { return threadId_ == CurrentThread::tid(); }

      // bool callingPendingFunctors() const { return callingPendingFunctors_; }
      bool eventHandling() const { return eventHandling_; }

      // boost库的代码
      void setContext(const boost::any& context)
      { context_ = context; }

      // boost库的代码
      const boost::any& getContext() const
      { return context_; }

      // boost库的代码
      boost::any* getMutableContext()
      { return &context_; }

      static EventLoop* getEventLoopOfCurrentThread();

    private:
      // 日志打印
      void abortNotInLoopThread();

      // eventfd的写事件
      void handleRead();  // waked up

      // 处理的是主动提交给当前 IO 线程执行的任务
      void doPendingFunctors();

      // 打印现在激活的channel
      void printActiveChannels() const; // DEBUG

      typedef std::vector<Channel*> ChannelList;

// 1. 事件循环状态
      // 是否正在进行事件循环
      bool looping_; /* atomic */

      // 是否需要退出事件循环:注意这是原子的
      std::atomic<bool> quit_;

      // 是否正在处理 IO 事件
      bool eventHandling_; /* atomic */

      // 是否正在执行任务队列中的任务：这是原子的
      bool callingPendingFunctors_; /* atomic */

      // 事件循环次数
      int64_t iteration_;

      // 创建当前 EventLoop 的线程 ID
      const pid_t threadId_;

// 2. IO 多路复用与定时器
      // IO 多路复用返回的时间
      Timestamp pollReturnTime_;

      // EventLoop拥有一个Poller和TimerQueue
      // IO多路复用
      std::unique_ptr<Poller> poller_;

      // IO多路复用的定时器
      std::unique_ptr<TimerQueue> timerQueue_;

// 3. 线程唤醒机制
      // 用于线程唤醒的 eventfd
      int wakeupFd_;
      // unlike in TimerQueue, which is an internal class,
      // we don't expose Channel to client.

      // 将 eventfd 封装成 Channel
      std::unique_ptr<Channel> wakeupChannel_;
    
      boost::any context_;

      // scratch variables
// 4. 就绪事件列表
      // 指针数组
      ChannelList activeChannels_;

      // 当前激活的事件
      Channel* currentActiveChannel_;

// 5. 跨线程任务队列
      mutable MutexLock mutex_;

      // using Functor = std::function<void()>;
      std::vector<Functor> pendingFunctors_ GUARDED_BY(mutex_);

    };
}  // namespace muduo::net

#endif  // MUDUO_NET_EVENTLOOP_H

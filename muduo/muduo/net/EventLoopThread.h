// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)
//
// This is a public header file, it must only include public header files.

#ifndef MUDUO_NET_EVENTLOOPTHREAD_H
#define MUDUO_NET_EVENTLOOPTHREAD_H

#include "muduo/base/Condition.h"
#include "muduo/base/Mutex.h"
#include "muduo/base/Thread.h"

namespace muduo::net
{
    // 事件循环
    class EventLoop;

    // 禁止拷贝
    class EventLoopThread : noncopyable
    {
    public:
      typedef std::function<void(EventLoop*)> ThreadInitCallback;
      // using ThreadInitCallback = std::function<void(EventLoop*)>;

      // 
      EventLoopThread(const ThreadInitCallback& cb = ThreadInitCallback(), const string& name = string());

      ~EventLoopThread();

      EventLoop* startLoop();

    private:
      void threadFunc();

      EventLoop* loop_ GUARDED_BY(mutex_);

      bool exiting_;

      Thread thread_;

      MutexLock mutex_;

      Condition cond_ GUARDED_BY(mutex_);

      ThreadInitCallback callback_;
    };

}  // namespace muduo

#endif  // MUDUO_NET_EVENTLOOPTHREAD_H

// 它将线程创建、EventLoop 创建、线程同步以及 EventLoop 指针的获取封装到了一起。
// Copyright 2010, Shuo Chen.  All rights reserved.
// http://code.google.com/p/muduo/
//
// Use of this source code is governed by a BSD-style license
// that can be found in the License file.

// Author: Shuo Chen (chenshuo at chenshuo dot com)

#include "muduo/net/EventLoop.h"

#include "muduo/base/Logging.h"
#include "muduo/base/Mutex.h"
#include "muduo/net/Channel.h"
#include "muduo/net/Poller.h"
#include "muduo/net/SocketsOps.h"
#include "muduo/net/TimerQueue.h"

#include <algorithm>

#include <signal.h>
#include <sys/eventfd.h>
#include <unistd.h>

using namespace muduo;
using namespace muduo::net;

namespace
{
    // 这里的 __thread 是 GCC 支持的线程局部存储关键字。
    // 保证一个线程一个EventLoop
    __thread EventLoop* t_loopInThisThread = 0;
    // 现代写法
    // thread_local EventLoop* t_loopInThisThread = nullptr;

    const int kPollTimeMs = 10000; // 单次等待的时间10秒

    // 个专门用来“敲门/报数”的、不占 pipe 双 fd 开销的内核计数器。
    // 1. 创建 eventfd
    int createEventfd()
    {
      // 内部计数器初始值为 0
      // 非阻塞模式 || 成功执行 exec 时自动关闭
      // eventfd 内部维护了一个由内核管理的 64 位无符号整数计数器。
      int evtfd = ::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);

      // 失败程序终止
      if (evtfd < 0)
      {
        LOG_SYSERR << "Failed in eventfd";
        abort();
      }
      return evtfd;
    }

    #pragma GCC diagnostic ignored "-Wold-style-cast"

    // 对象里面，注册一个信号捕捉
    class IgnoreSigPipe
    {
    public:
        IgnoreSigPipe()
        {
          ::signal(SIGPIPE, SIG_IGN);
          // LOG_TRACE << "Ignore SIGPIPE";
        }
    };

    #pragma GCC diagnostic error "-Wold-style-cast"

    IgnoreSigPipe initObj;

}  // namespace

// 线程局部存储
EventLoop* EventLoop::getEventLoopOfCurrentThread()
{
  return t_loopInThisThread;
}


EventLoop::EventLoop()
  : looping_(false),   // 是否正在进行事件循环

    // 是否需要退出事件循环:注意这是原子的
    quit_(false),  

     // 是否正在处理 IO 事件
    eventHandling_(false),  

    // 是否正在执行任务队列中的任务
    callingPendingFunctors_(false), 

    // 循环计数
    iteration_(0), 

    // 保存创建当前对象的线程ID
    threadId_(CurrentThread::tid()),

    // 创建IO多路复用器
    poller_(Poller::newDefaultPoller(this)),

    // 创建定时器队列
    timerQueue_(new TimerQueue(this)),

    // 创建用于线程唤醒的eventfd
    wakeupFd_(createEventfd()),

    // 将eventfd封装成Channel
    wakeupChannel_(new Channel(this, wakeupFd_)),
    
    // 当前激活的事件
    currentActiveChannel_(NULL)
{
  // 1.提示EventLoop已经构造完成了
  LOG_DEBUG << "EventLoop created " << this << " in thread " << threadId_;

  // 2.检查线程的局部缓存
  // 如果有EventLoop,终止
  if (t_loopInThisThread)
  {
    LOG_FATAL << "Another EventLoop " << t_loopInThisThread << " exists in this thread " << threadId_;
  }
  else // 没有，赋值线程局部存储
  {
    t_loopInThisThread = this;
  }

  // 
  // 3.注册唤醒线程的事件
  // channel的注册读事件

// eventfd的读事件
  wakeupChannel_->setReadCallback(std::bind(&EventLoop::handleRead, this));

  // we are always reading the wakeupfd
  // 4.开启读事件的监听，设置开始处理读事件
// 关注eventfd的事件
  wakeupChannel_->enableReading();
}

EventLoop::~EventLoop()
{
  // 打印日志
  LOG_DEBUG << "EventLoop " << this << " of thread " << threadId_ << " destructs in thread " << CurrentThread::tid();

  // eventfd不再关注任何事件了
  wakeupChannel_->disableAll();  // 不再关注任何事件

  // poller移除这个文件描述符的监听
  wakeupChannel_->remove();      // 移除出

  // 关闭eventfd文件描述符
  ::close(wakeupFd_);        // 关闭eventfd文件描述符
  
  // 线程局部存储置空
  t_loopInThisThread = NULL; // 线程局部存储
}

void EventLoop::loop()
{
  // 防止重复进入事件循环
  assert(!looping_);

  // 确保在所属线程中运行, 进行线程id的比较判断
  assertInLoopThread();

  looping_ = true; // 开始进行循环了，

  // 不退出
  quit_ = false;  // FIXME: what if someone calls quit() before loop() ?

  // 打印日志
  LOG_TRACE << "EventLoop " << this << " start looping";

  while (!quit_)
  {
    // 1. 清空上一次的就绪事件, 里面放的Channel*
    activeChannels_.clear();

// 2. 等待IO事件发生
    pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);

    // 3. 更新循环次数
    ++iteration_;

    if (Logger::logLevel() <= Logger::TRACE)
    {
      printActiveChannels();
    }
    // TODO sort channel by priority

// 4. 遍历所有就绪事件
    eventHandling_ = true;
    
    for (Channel* channel : activeChannels_)
    {
      currentActiveChannel_ = channel;

       // 5. 调用对应的回调函数,
       // handleEvent() 处理的是已经发生的 IO 事件
      currentActiveChannel_->handleEvent(pollReturnTime_);  // 执行Channel中绑定的回调函数
    }

    currentActiveChannel_ = NULL;
    eventHandling_ = false;

// 6. 执行待处理任务
    // doPendingFunctors() 处理的是主动提交给当前 IO 线程执行的任务。
    doPendingFunctors();  // 执行vector中保存的回调函数
  }

  LOG_TRACE << "EventLoop " << this << " stop looping";
  looping_ = false;
}

void EventLoop::quit()
{
  quit_ = true;
  if (!isInLoopThread())
  {
    wakeup();
  }
}

// using Functor = std::function<void()>;
void EventLoop::runInLoop(Functor cb)
{
  if (isInLoopThread()) // 判断当前执行代码的线程，是否为 EventLoop 所属线程。
  {
    cb();               // 如果是，就立即执行任务。
  }
  else
  {
    queueInLoop(std::move(cb)); // 如果不是，就将任务加入任务队列，交给所属线程执行。
  }
}

void EventLoop::queueInLoop(Functor cb)
{
  // 1.第一，将任务加入队列。
  {
    MutexLockGuard lock(mutex_);
    pendingFunctors_.push_back(std::move(cb));
  }

  // 2.第二，根据需要唤醒 IO 线程。
  if (!isInLoopThread() || callingPendingFunctors_)
  {
    wakeup();
  }
}

// 
size_t EventLoop::queueSize() const
{
  MutexLockGuard lock(mutex_);
  return pendingFunctors_.size();
}

// 
TimerId EventLoop::runAt(Timestamp time, TimerCallback cb)
{
  return timerQueue_->addTimer(std::move(cb), time, 0.0);
}

TimerId EventLoop::runAfter(double delay, TimerCallback cb)
{
  Timestamp time(addTime(Timestamp::now(), delay));
  return runAt(time, std::move(cb));
}

TimerId EventLoop::runEvery(double interval, TimerCallback cb)
{
  Timestamp time(addTime(Timestamp::now(), interval));
  return timerQueue_->addTimer(std::move(cb), time, interval);
}

void EventLoop::cancel(TimerId timerId)
{
  return timerQueue_->cancel(timerId);
}

void EventLoop::updateChannel(Channel* channel)
{
  assert(channel->ownerLoop() == this);
  assertInLoopThread();
  poller_->updateChannel(channel);
}

void EventLoop::removeChannel(Channel* channel)
{
  assert(channel->ownerLoop() == this);
  assertInLoopThread();
  if (eventHandling_)
  {
    assert(currentActiveChannel_ == channel ||
           std::find(activeChannels_.begin(), activeChannels_.end(), channel) == activeChannels_.end());
  }
  poller_->removeChannel(channel);
}

bool EventLoop::hasChannel(Channel* channel)
{
  assert(channel->ownerLoop() == this);
  assertInLoopThread();
  return poller_->hasChannel(channel);
}

void EventLoop::abortNotInLoopThread()
{
  LOG_FATAL << "EventLoop::abortNotInLoopThread - EventLoop " << this
            << " was created in threadId_ = " << threadId_
            << ", current thread id = " <<  CurrentThread::tid();
}

// 2. wakeup() 唤醒线程
// 向 eventfd 写入一个 8 字节的整数 1。
// 此时 eventfd 变得可读，正在等待的 epoll_wait() 就可以返回了。
void EventLoop::wakeup()
{
  uint64_t one = 1;
  ssize_t n = sockets::write(wakeupFd_, &one, sizeof one);

  if (n != sizeof one)
  {
    LOG_ERROR << "EventLoop::wakeup() writes " << n << " bytes instead of 8";
  }
}

// 3. handleRead() 处理唤醒事件
void EventLoop::handleRead()
{
  uint64_t one = 1;
  ssize_t n = sockets::read(wakeupFd_, &one, sizeof one);
  if (n != sizeof one)
  {
    LOG_ERROR << "EventLoop::handleRead() reads " << n << " bytes instead of 8";
  }
}

void EventLoop::doPendingFunctors()
{
  // 创建局部任务容器
  std::vector<Functor> functors;
  callingPendingFunctors_ = true;

  {
    MutexLockGuard lock(mutex_);

    // 交换两个vector
    functors.swap(pendingFunctors_);
  }

  // 执行所有任务
  for (const Functor& functor : functors)
  {
    functor();
  }

  callingPendingFunctors_ = false;
}

// 打印日志信息
void EventLoop::printActiveChannels() const
{
  for (const Channel* channel : activeChannels_)
  {
    LOG_TRACE << "{" << channel->reventsToString() << "} ";
  }
}


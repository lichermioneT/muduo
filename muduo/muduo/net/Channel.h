#ifndef MUDUO_NET_CHANNEL_H
#define MUDUO_NET_CHANNEL_H

#include "muduo/base/noncopyable.h"
#include "muduo/base/Timestamp.h"

#include <functional>
#include <memory>

namespace muduo::net
{
      class EventLoop;

      // Channel 负责管理一个文件描述符所关注的事件，以及事件发生后应该执行的回调函数。
      // 1.- 文件描述符 fd。
      // 2.- 关注的事件，例如读事件、写事件。
      // 3.- 事件对应的回调函数。
      class Channel : noncopyable
      {
      public:
        // 可调用对象,回调函数
        // 这是IO事件
        typedef std::function<void()> EventCallback;
        typedef std::function<void(Timestamp)> ReadEventCallback;

        // c++11
        // using EventCallback = std::function<void()>;
        // using ReadEventCallback = std::function<void(Timestamp)>;

        Channel(EventLoop* loop, int fd);
        ~Channel();
        
        // 执行IO事件:读，写，错误，关闭。
        void handleEvent(Timestamp receiveTime);

        // 这些函数的作用就是注册回调。
        // 有数据可读、连接请求到来、对端关闭写方向等
        void setReadCallback(ReadEventCallback cb) { readCallback_ = std::move(cb); }

        // 套接字可写
        void setWriteCallback(EventCallback cb) { writeCallback_ = std::move(cb); }

        // 满足挂断处理条件
        void setCloseCallback(EventCallback cb) { closeCallback_ = std::move(cb); }

        // 发生错误事件
        void setErrorCallback(EventCallback cb) { errorCallback_ = std::move(cb); }

        // 智能指针！！！
        void tie(const std::shared_ptr<void>&);

        // 文件描述符
        int fd() const { return fd_; }

        // 我想关注什么事件
        int events() const { return events_; }

        // 实际发了什么
        void set_revents(int revt) { revents_ = revt; } // used by pollers

        // 不关注任事件，这里置零
        bool isNoneEvent() const { return events_ == kNoneEvent; }

        // update()是更新到内核里面去
        // 开启读事件
        void enableReading() { events_ |= kReadEvent; update(); }

        // update()是更新到内核里面去
        // 关闭读事件
        void disableReading() { events_ &= ~kReadEvent; update(); }
        
        // update()是更新到内核里面去
        // 开启写事件
        void enableWriting() { events_ |= kWriteEvent; update(); }

        // update()是更新到内核里面去
        // 关闭写事件
        void disableWriting() { events_ &= ~kWriteEvent; update(); }

        // update()是更新到内核里面去
        // 全部关闭了，读写等待。
        void disableAll() { events_ = kNoneEvent; update(); }

        // 判读是否开启写事件
        bool isWriting() const { return events_ & kWriteEvent; }
        
        // 判断是否开启读事件
        bool isReading() const { return events_ & kReadEvent; }
        
        // 
        int index() { return index_; }

        // 
        void set_index(int idx) { index_ = idx; }

        string reventsToString() const;

        string eventsToString() const;

        void doNotLogHup() { logHup_ = false; }

        EventLoop* ownerLoop() { return loop_; }

        void remove();

      private:
        static string eventsToString(int fd, int ev);

        void update();
        
        void handleEventWithGuard(Timestamp receiveTime);
        
        // 事件常量，属于整个类
        static const int kNoneEvent;  // 不关注任何事件
        static const int kReadEvent;  // 读事件
        static const int kWriteEvent; // 写事件

        // 基础信息
        EventLoop* loop_;   // 所属事件循环
        const int  fd_;     // 管理文件描述符编号

        // 事件管理
        int        events_;  //  // 用户关注的事件
        int        revents_; // it's the received event types of epoll or poll  // 实际发生的事件
        int        index_; // used by Poller.  // // Poller 使用的状态或索引

        // 日志信息
        bool       logHup_; // 是否记录挂断日志

        // 声明周期
        std::weak_ptr<void> tie_; // 弱引用关联的对象
        bool tied_;               // 是否已经关联对象
        
        // 状态管理
        bool eventHandling_;      // 是否正在处理事件
        bool addedToLoop_;        // 是否已加入事件循环管理

        // 回调函数
        ReadEventCallback readCallback_; // 读事件回调，带时间
        EventCallback writeCallback_;    // 写事件回调
        EventCallback closeCallback_;    // 关闭事件回调
        EventCallback errorCallback_;    // 错误事件回调
        // c++11
        // using EventCallback = std::function<void()>;
        // using ReadEventCallback = std::function<void(Timestamp)>;
    };

}  // namespace muduo::net

#endif  // MUDUO_NET_CHANNEL_H
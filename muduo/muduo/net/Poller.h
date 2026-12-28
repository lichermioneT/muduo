

#ifndef MUDUO_NET_POLLER_H
#define MUDUO_NET_POLLER_H

#include <map>
#include <vector>

#include "muduo/base/Timestamp.h"
#include "muduo/net/EventLoop.h"

namespace muduo
{
  namespace net
  {

    class Channel;

    // 这是一个纯虚函数，纯虚函数只是为了声明接口，不能实例化对象的
    // 
    ///
    /// Base class for IO Multiplexing
    ///
    /// This class doesn't own the Channel objects.
    class Poller : noncopyable
    {
      public:
        
        // 指针数据
        // 本轮就绪的 Channel
        typedef std::vector<Channel*> ChannelList;
        // c11 
        // using ChannelList = std::vector<Channel*>;

        Poller(EventLoop* loop);
        
        virtual ~Poller();

        /// Polls the I/O events.
        /// Must be called in the loop thread.

        // poll —— 等待 IO 事件
        virtual Timestamp poll(int timeoutMs, ChannelList* activeChannels) = 0;

        /// Changes the interested I/O events.
        /// Must be called in the loop thread.

        // updateChannel —— 添加或修改监听事件
        virtual void updateChannel(Channel* channel) = 0;

        /// Remove the channel, when it destructs.
        /// Must be called in the loop thread.

        // removeChannel —— 移除 Channel
        virtual void removeChannel(Channel* channel) = 0;

        // hasChannel 判断 Channel 是否存在
        virtual bool hasChannel(Channel* channel) const;

        // new一个Poller的对象，然后返回指针给调用者
        static Poller* newDefaultPoller(EventLoop* loop);

        void assertInLoopThread() const
        {
          ownerLoop_->assertInLoopThread();
        }

      protected:
        // c11
        // using ChannelMap = std::map<int, Channel*>;

        // Poller 当前管理的 Channel
        typedef std::map<int, Channel*> ChannelMap;
        ChannelMap channels_;

      private:
        // One Loop Per Thread，一个 IO 线程对应一个 EventLoop。
        EventLoop* ownerLoop_;
    };

  }  // namespace net
}  // namespace muduo

#endif  // MUDUO_NET_POLLER_H

// Channel 负责描述事件和处理事件，
// Poller 负责监听和发现事件，
// EventLoop 负责循环和调度事件。
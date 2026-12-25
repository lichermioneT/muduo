# muduo 源码阅读与实战 · 21 天打卡表

每天约 2 小时。用 15 分钟回忆昨天的调用链，40 分钟跟源码，55 分钟写代码或调试，10 分钟复盘。验收没通过就沿用当天任务。优先在已有 Reactor 项目上补齐功能。

- **讲解**　合上源码，能画出调用顺序，说明对象归属、线程和设计原因。
- **实操**　能独立修改示例，用断点、日志或测试证明行为符合预期。
- **手写**　能从空函数写出关键逻辑，允许查系统调用签名。无需默写整个类。
- 每天按箭头点击 [官方仓库](https://github.com/chenshuo/muduo) 文件。聚焦当天列出的函数，同一文件会分几天看。

## 起步

在已安装 g++、CMake、make、Boost 头文件和 nc 的 Linux 环境运行。

```bash
git clone https://github.com/chenshuo/muduo.git
cd muduo
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target simple_echo -j 4
./build/bin/simple_echo
```

另开终端执行 `nc 127.0.0.1 2007`。若 CMake 4.x 报旧策略兼容错误，配置时追加 `-DCMAKE_POLICY_VERSION_MINIMUM=3.5`。

## 第1周 · 单线程事件分发

### 第 1 天　跑通回显 ｜ 实操

[main.cc](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/main.cc) → [echo.h](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/echo.h) → [echo.cc](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/echo.cc)

重点看 main → start → loop，找出监听端口和回调注册位置。

- [ ] 用两个 nc 客户端连接，分别发不同内容，各自收到自己的数据。断开一个后另一个仍可用。

### 第 2 天　回调从哪里来 ｜ 实操

[Callbacks.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/Callbacks.h) → [echo.h](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/echo.h) → [echo.cc](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/echo.cc) → [TcpServer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpServer.cc)

重点看 ConnectionCallback、MessageCallback、setMessageCallback、newConnection。

- [ ] 把 bind 改成 lambda。说清 this、conn、buf 的来源，指出 TcpServer 把回调交给连接的那一行。

### 第 3 天　事件循环 ｜ 手写

[EventLoop.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.h) → [EventLoop.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.cc) → [EventLoop_unittest.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/tests/EventLoop_unittest.cc)

重点看 只看构造、loop、quit。标出 poller_、activeChannels_ 和 pendingFunctors_。

- [ ] 合上源码写出一轮事件循环。解释没有网络消息时线程在哪里等待，以及为什么仍可能被唤醒。

### 第 4 天　事件分发 ｜ 手写

[Channel.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/Channel.h) → [Channel.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Channel.cc)

重点看 enableReading、update、handleEventWithGuard。暂时跳过 tie。

- [ ] 实现一个 Channel，模拟可读事件触发回调。解释 events_ 和 revents_ 分别由谁设置。

### 第 5 天　多路复用接口 ｜ 讲解

[Poller.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/Poller.h) → [Poller.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Poller.cc) → [DefaultPoller.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/poller/DefaultPoller.cc)

重点看 newDefaultPoller、poll、updateChannel、removeChannel。

- [ ] 画出 EventLoop、Poller、Channel 的关系。指出谁持有 Channel 指针、谁负责销毁对象，并对照自己项目的 Dispatcher。

### 第 6 天　epoll 实现 ｜ 手写

[EPollPoller.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/poller/EPollPoller.h) → [EPollPoller.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/poller/EPollPoller.cc)

重点看 先看 poll 和 fillActiveChannels，再看 updateChannel、removeChannel、update。

- [ ] 写出 ADD、MOD、DEL 的分支。推演首次监听、取消全部事件、再次监听、彻底移除时的状态变化。

### 第 7 天　第一周验收 ｜ 手写

[EventLoop.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.cc) → [Channel.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Channel.cc) → [EPollPoller.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/poller/EPollPoller.cc)

重点看 串起 poll → handleEvent → 回调。

- [ ] 用 pipe 或 socketpair 注册读端，写入 hello 后回调只读取一次，移除监听后继续写入不再触发。能定位重复触发的原因。

## 第2周 · TCP 连接与缓冲区

### 第 8 天　套接字封装 ｜ 实操

[InetAddress.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/InetAddress.h) → [Socket.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Socket.cc) → [SocketsOps.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/SocketsOps.cc)

重点看 bindAddress、listen、accept、close、createNonblockingOrDie。

- [ ] 写一个不可拷贝的 Socket 封装，用作用域结束自动关闭 fd。解释为何 Channel 不再关闭同一个 fd。

### 第 9 天　接收连接 ｜ 手写

[Acceptor.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Acceptor.cc) → [Channel.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Channel.cc)

重点看 监听 Channel 的回调注册、listen、handleRead、newConnectionCallback_。

- [ ] 用监听 fd 接收连接，打印新 fd 与对端地址。讲清监听 fd 和连接 fd 的区别，了解 idleFd_ 的用途。

### 第 10 天　连接分配 ｜ 讲解

[TcpServer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpServer.cc) → [TcpConnection.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpConnection.h) → [TcpConnection.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpConnection.cc)

重点看 start、newConnection、connectEstablished。

- [ ] 在这三个函数打断点，记录连接名、线程 ID 和 fd。指出加入连接表、注册读事件、通知业务层的顺序。

### 第 11 天　收包缓冲区 ｜ 手写

[Buffer.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/Buffer.h) → [Buffer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Buffer.cc) → [Buffer_unittest.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/tests/Buffer_unittest.cc)

重点看 readerIndex_、writerIndex_、retrieve、append、makeSpace、readFd。

- [ ] 依次追加 abc、取走 ab、追加 def，读出 cdef。解释 readv 的第二块空间何时使用，用小容量测试扩容。

### 第 12 天　收到数据 ｜ 实操

[TcpConnection.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpConnection.cc) → [echo.cc](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/echo.cc)

重点看 handleRead → messageCallback_ → onMessage。

- [ ] 打印每次读取的字节数。用换行符分帧，输入半行时保留数据，一次输入两行时分别回显。解释读取 0 字节的含义。

### 第 13 天　部分写入 ｜ 手写

[TcpConnection.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpConnection.cc) → [Buffer.h](https://github.com/chenshuo/muduo/blob/master/muduo/net/Buffer.h)

重点看 send、sendInLoop、handleWrite、enableWriting、disableWriting。

- [ ] 让本地客户端暂停读取，连续发送有限量数据，观察积压。恢复读取后核对字节顺序和数量，确认写缓冲清空后取消写监听。

### 第 14 天　连接销毁与第二周验收 ｜ 手写

[Channel.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/Channel.cc) → [TcpConnection.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpConnection.cc) → [TcpServer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpServer.cc)

重点看 tie、handleClose、removeConnection、removeConnectionInLoop、connectDestroyed。

- [ ] 完成单线程回显。反复连接和断开后检查连接表和 fd 数回到基线。画出强弱引用，解释为什么销毁可能要延后。

## 第3周 · 多线程调度与综合验证

### 第 15 天　启动 IO 线程 ｜ 讲解

[Thread.cc](https://github.com/chenshuo/muduo/blob/master/muduo/base/Thread.cc) → [EventLoopThread.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoopThread.cc)

重点看 startLoop、threadFunc、条件变量与局部 EventLoop 的生命周期。

- [ ] 画出主线程等待和子线程通知的时间线。解释为什么 startLoop 返回时可以拿到 loop 指针，以及线程退出后的风险。

### 第 16 天　分配新连接 ｜ 实操

[EventLoopThreadPool.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoopThreadPool.cc) → [TcpServer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpServer.cc) → [EventLoopThreadPool_unittest.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/tests/EventLoopThreadPool_unittest.cc)

重点看 start、getNextLoop、setThreadNum。

- [ ] 在 EchoServer 构造函数内加 server_.setThreadNum(3)，打印线程 ID。保持 6 个连接，记录分配顺序，再与 0 个工作线程比较。

### 第 17 天　跨线程投递 ｜ 手写

[EventLoop.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.cc)

重点看 runInLoop、queueInLoop、wakeup、handleRead、doPendingFunctors。

- [ ] 从另一个线程投递任务，记录投递和执行线程 ID。解释什么情况下直接执行，为什么交换队列后再释放锁执行回调。

### 第 18 天　多线程验收 ｜ 手写

[EventLoopThread.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoopThread.cc) → [EventLoopThreadPool.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoopThreadPool.cc) → [EventLoop.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.cc) → [TcpServer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpServer.cc)

重点看 把线程池、任务队列、连接分配接到自己的服务器。

- [ ] 实现主线程接收、两个 IO 线程处理。让 4 个客户端反复收发，核对同一连接始终由同一 IO 线程处理读写。

### 第 19 天　定时器 ｜ 实操

[EventLoop.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.cc) → [TimerQueue.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TimerQueue.cc) → [TimerQueue_unittest.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/tests/TimerQueue_unittest.cc)

重点看 runAfter、runEvery、cancel、handleRead、reset。

- [ ] 每秒打印一次连接数，打印 3 次后取消。解释最早到期时间变化时如何重新设置 timerfd。

### 第 20 天　异步日志 ｜ 讲解

[AsyncLogging.cc](https://github.com/chenshuo/muduo/blob/master/muduo/base/AsyncLogging.cc)

重点看 append、threadFunc、缓冲区交换和条件变量。

- [ ] 画出业务线程写入、后台线程取走、落盘的流程。指出磁盘写入是否持有生产者使用的锁，解释积压时的处理策略。

### 第 21 天　最终验收 ｜ 手写

[main.cc](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/main.cc) → [echo.cc](https://github.com/chenshuo/muduo/blob/master/examples/simple/echo/echo.cc) → [TcpServer.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpServer.cc) → [TcpConnection.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/TcpConnection.cc) → [EventLoop.cc](https://github.com/chenshuo/muduo/blob/master/muduo/net/EventLoop.cc)

重点看 用自己的 Reactor 替换官方回显示例底层，回看三条调用链。

- [ ] 演示多客户端、分帧、慢读和断开重连。保留测试命令、实际输出和一个排错记录，脱稿讲解连接建立、收发、销毁。

## 面试前自测

1. 客户端发来一行数据，从 epoll_wait 到 onMessage 中间经过谁？每个回调在哪里注册？
2. 一次 write 只写出 300 / 1000 字节，剩下的 700 字节交给谁？下一条消息如何保持顺序？
3. IO 线程阻塞时，其他线程怎样让它执行任务？eventfd 里保存的是任务本身吗？
4. 读回调期间连接被移出连接表，谁保证对象存活？Channel::tie 和 shared_from_this 各自保护哪个阶段？
5. 你的 Reactor 与 muduo 在连接归属、任务唤醒和缓冲区设计上有什么差异？各拿一次调试结果说明。

复盘时为每题写下「我的解释 / 对应函数 / 验证结果」。如果时间紧，先完成第 1～18 天和第 21 天，再补定时器与日志。


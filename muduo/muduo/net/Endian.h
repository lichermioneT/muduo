#ifndef MUDUO_NET_ENDIAN_H
#define MUDUO_NET_ENDIAN_H

#include <stdint.h>
#include <endian.h>

namespace muduo::net::sockest
{
      #pragma GCC diagnostic push                          // 保存当前编译器的警告设置
      #pragma GCC diagnostic ignored "-Wconversion"        // 忽略可能改变数值的隐式类型转换警告
      #pragma GCC diagnostic ignored "-Wold-style-cast"    // 忽略 C 风格强制类型转换警告

      // h to b e
      // host to big endpoint

      // 64位主要是应用层，协议层的64位整数
      // 32主要是ip地址
      // 16主要是port端口

      // 主机--网络
      inline uint64_t hostToNetwork64(uint64_t host64)
      {
        return htobe64(host64);
      }

      inline uint32_t hostToNetwork32(uint32_t host32)
      {
        return htobe32(host32);
      }

      inline uint16_t hostToNetwork16(uint16_t host16)
      {
        return htobe16(host16);
      }

      // 网络--主机
      inline uint64_t networkToHost64(uint64_t net64)
      {
        return be64toh(net64);
      }

      inline uint32_t networkToHost32(uint32_t net32)
      {
        return be32toh(net32);
      }

      inline uint16_t networkToHost16(uint16_t net16)
      {
        return be16toh(net16);
      }

      #pragma GCC diagnostic pop               // 恢复之前保存的警告设置
}  // namespace muduo::net::sockets

#endif  // MUDUO_NET_ENDIAN_H

// 命名空间muduo::net::sockets
// 主要是 64位,32位,16位，无符号整型的网络字节序的转换
#ifndef MUDUO_BASE_TYPES_H
#define MUDUO_BASE_TYPES_H

#include <stdint.h>
#include <string.h>  // memset
#include <string>

#ifndef NDEBUG
#include <assert.h>
#endif

///
/// The most common stuffs.
///
namespace muduo
{
  using std::string;

  // 这里封装一下，就不用传入零了。
  inline void memZero(void* p, size_t n)
  {
    memset(p, 0, n);
  }

  // 显示的隐士类型转换
  // auto ret = implicit_cast<int>(22.4); // 将22.4转换成int
  template<typename To, typename From>
  inline To implicit_cast(From const &f)
  {
    return f;
  }

  template<typename To, typename From>     // use like this: down_cast<T*>(foo);
  inline To down_cast(From* f)                     // so we only accept pointers
  {
    if (false)
    {
      implicit_cast<From*, To>(0);
    }

  #if !defined(NDEBUG) && !defined(GOOGLE_PROTOBUF_NO_RTTI)
    assert(f == NULL || dynamic_cast<To>(f) != NULL);  // RTTI: debug mode only!
  #endif
    return static_cast<To>(f);
  }

}  // namespace muduo

#endif  // MUDUO_BASE_TYPES_H

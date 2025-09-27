#pragma once
#include <vector>
#include <initializer_list>

template <class T, size_t N,
  class _Alloc = std::allocator<T>>
class inline_vector
{
public:
  typedef T value_type;
  typedef value_type* pointer;
  typedef const value_type* const_pointer;
  typedef value_type* iterator;
  typedef const value_type* const_iterator;
  typedef value_type& reference;
  typedef const value_type& const_reference;
  typedef size_t size_type;
  typedef ptrdiff_t difference_type;

  inline_vector() noexcept:
    _size(0)
  {}
  inline_vector(std::initializer_list<T> __ls):
    _size(0)
  {
    if (__ls.size() <= N) {
      for (const T& __x: __ls)
        new(_buf + sizeof(T) * _size++) T(__x);
    }
    else {
      new(_buf) std::vector<T>(__ls);
      _size = _vec.size();
    }
  }
  ~inline_vector() {
    if (_size <= N) {
      for (size_t __i = 0; __i < _size; ++__i) {
        T *__x = reinterpret_cast<T *>(_buf + __i * sizeof(T));
        __x->~T();
      }
    }
    else
      _vec.~vector();
  }
  iterator begin() {
    if (_size <= N)
      return reinterpret_cast<iterator>(_buf);
    return _vec.data();
  }
  const_iterator begin() const {
    if (_size <= N)
      return reinterpret_cast<const_iterator>(_buf);
    return _vec.data();
  }
  iterator end() {
    if (_size <= N)
      return reinterpret_cast<iterator>(_buf) + _size;
    return _vec.data() + _vec.size();
  }
  const_iterator end() const {
    if (_size <= N)
      return reinterpret_cast<const_iterator>(_buf) + _size;
    return _vec.data() + _vec.size();
  }
  void push_back(const T& __x) {
    if (_size < N)
      new(_buf + sizeof(T) * _size++) T(__x);
    else if (_size > N)
      _vec.push_back(__x);
    else {
      _spill_to_heap();
      _vec.push_back(__x);
      ++_size;
    }
  }
  void push_back(T&& __x) {
    if (_size < N)
      new(_buf + sizeof(T) * _size++) T(std::move(__x));
    else if (_size > N)
      _vec.push_back(std::move(__x));
    else {
      _spill_to_heap();
      _vec.push_back(std::move(__x));
      ++_size;
    }
  }
  template<typename... Ts>
  void emplace_back(Ts&&... __args) {
    if (_size < N)
      new(_buf + sizeof(T) * _size++) T(std::forward<Ts>(__args)...);
    else if (_size > N)
      _vec.emplace_back(std::forward<Ts>(__args)...);
    else {
      _spill_to_heap();
      _vec.emplace_back(std::forward<Ts>(__args)...);
      ++_size;
    }
  }
  bool spilled() const noexcept {
    return (_size > N);
  }

private:
  void _spill_to_heap() {
    alignas(T) char __tmp[N * sizeof(T)];
    memcpy(__tmp, _buf, sizeof(_buf));
    new(_buf) std::vector<T>();
    _vec.reserve(N << 1);
    for (size_t __i = 0; __i < N; ++__i) {
      T* __x = reinterpret_cast<T *>(__tmp + __i * sizeof(T));
      _vec.emplace_back(std::move(*__x));
    }
  }

  union {
    alignas(T) char _buf[N * sizeof(T)];
    std::vector<T, _Alloc> _vec;
  };
  size_t _size;
};

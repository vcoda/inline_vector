#pragma once
#include <vector>
#include <limits>
#include <initializer_list>

template <class T, size_t _N,
  class _Alloc = std::allocator<T>>
class inline_vector
{
    static_assert(_N < std::numeric_limits<unsigned char>::max(),
        "inline vector capacity exceeds implementation-defined limit");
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

  inline_vector() noexcept: _size(0) {}
  inline_vector(std::initializer_list<T> __ls);
  ~inline_vector();

  iterator begin() noexcept
    { return !spilled() ? reinterpret_cast<iterator>(_buf) : _vec.data(); }
  const_iterator begin() const noexcept
    { return !spilled() ? reinterpret_cast<const_iterator>(_buf) : _vec.data(); }
  iterator end() noexcept
    { return !spilled() ? reinterpret_cast<iterator>(_buf) + _size : _vec.data() + _vec.size(); }
  const_iterator end() const noexcept
    { return !spilled() ? reinterpret_cast<const_iterator>(_buf) + _size : _vec.data() + _vec.size(); }

  void push_back(const T& __x);
  void push_back(T&& __x);
  template<typename... Ts>
  void emplace_back(Ts&&... __args);

  size_type size() const noexcept
    { return !spilled() ? _size : _vec.size(); }
  size_type max_size() const noexcept
    { return size_type(-1) / sizeof(T); }
  size_type capacity() const noexcept
    { return !spilled() ? _capacity() : _vec.capacity(); }
  bool empty() const noexcept
    { return !spilled() ? !_size : _vec.empty(); }
  bool spilled() const noexcept
    { return _size > _capacity(); }

  reference operator[](size_type __n)
    { return !spilled() ? reinterpret_cast<iterator>(_buf)[__n] : _vec[__n]; }
  const_reference operator[](size_type __n) const
    { return !spilled() ? reinterpret_cast<iterator>(_buf)[__n] : _vec[__n]; }

private:
  static constexpr size_type _capacity() noexcept {
    constexpr size_type __M = sizeof(std::vector<T, _Alloc>) / sizeof(T);
    return (_N > __M) ? _N : __M;
  }

  void _spill_to_heap();

  union {
    alignas(T) char _buf[_N * sizeof(T)];
    std::vector<T, _Alloc> _vec;
  };
  unsigned char _size;
};

template <class T, size_t _N, class _Alloc>
inline inline_vector<T, _N, _Alloc>::inline_vector(std::initializer_list<T> __ls):
    _size(0)
{
  if (__ls.size() <= _capacity()) {
    for (const T& __x: __ls)
      new(_buf + sizeof(T) * _size++) T(__x);
  }
  else {
    new(_buf) std::vector<T>(__ls);
    _size = static_cast<unsigned char>(_vec.size());
  }
}

template <class T, size_t _N, class _Alloc>
inline inline_vector<T, _N, _Alloc>::~inline_vector() {
  if (_size <= _capacity()) {
    for (size_t __i = 0; __i < _size; ++__i) {
      T *__x = reinterpret_cast<T *>(_buf + __i * sizeof(T));
      __x->~T();
    }
  }
  else
    _vec.~vector();
}

template <class T, size_t _N, class _Alloc>
void inline_vector<T, _N, _Alloc>::push_back(const T& __x) {
  if (_size < _capacity())
    new(_buf + sizeof(T) * _size++) T(__x);
  else if (_size > _capacity())
    _vec.push_back(__x);
  else {
    _spill_to_heap();
    _vec.push_back(__x);
    ++_size;
  }
}

template <class T, size_t _N, class _Alloc>
inline void inline_vector<T, _N, _Alloc>::push_back(T&& __x) {
  if (_size < _capacity())
    new(_buf + sizeof(T) * _size++) T(std::move(__x));
  else if (_size > _capacity())
    _vec.push_back(std::move(__x));
  else {
    _spill_to_heap();
    _vec.push_back(std::move(__x));
    ++_size;
  }
}

template <class T, size_t _N, class _Alloc>
template<typename... Ts>
inline void inline_vector<T, _N, _Alloc>::emplace_back(Ts&&... __args) {
  if (_size < _capacity())
    new(_buf + sizeof(T) * _size++) T(std::forward<Ts>(__args)...);
  else if (_size > _capacity())
    _vec.emplace_back(std::forward<Ts>(__args)...);
  else {
    _spill_to_heap();
    _vec.emplace_back(std::forward<Ts>(__args)...);
    ++_size;
  }
}

template <class T, size_t _N, class _Alloc>
inline void inline_vector<T, _N, _Alloc>::_spill_to_heap() {
  constexpr size_t __size_bytes = _capacity() * sizeof(T);
  alignas(T) char __tmp[__size_bytes];
  memcpy(__tmp, _buf, __size_bytes);
  new(_buf) std::vector<T>();
  _vec.reserve(_capacity() << 1);
  for (size_t __i = 0; __i < _capacity(); ++__i) {
    T *__x = reinterpret_cast<T *>(__tmp + __i * sizeof(T));
    _vec.emplace_back(std::move(*__x));
  }
}

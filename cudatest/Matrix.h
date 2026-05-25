#ifndef __Matrix_h
#define __Matrix_h

#include "CUDAArray.h"
#include <cassert>

template <typename T, typename Allocator = cg::ArrayAllocator>
class Matrix
{
public:
  using type = Matrix<T, Allocator>;
  using value_type = T;

  static auto New(unsigned m, unsigned n)
  {
    assert(m > 0 && n > 0);

    type mat;

    mat._m = m;
    mat._n = n;
    mat._data = Allocator::template allocate<T>(m * n);
    return mat;
  }

  void destroy()
  {
    Allocator::template free<T>(_data);
    _data = nullptr;
    _m = _n = 0;
  }

  HOST DEVICE
  auto m() const
  {
    return _m;
  }

  HOST DEVICE
  auto n() const
  {
    return _n;
  }

  HOST DEVICE
  auto size() const
  {
    return _m * _n;
  }

  HOST DEVICE
  const T& operator ()(unsigned i, unsigned j) const
  {
#ifndef __NVCC__
    assert(i < _m && j < _n);
#endif // __NVCC__
    return _data[i * _n + j];
  }

  HOST DEVICE
  T& operator ()(unsigned i, unsigned j)
  {
#ifndef __NVCC__
    assert(i < _m && j < _n);
#endif // __NVCC__
    return _data[i * _n + j];
  }

  HOST DEVICE
  const T& operator ()(unsigned i) const
  {
#ifndef __NVCC__
    assert(i < _m * _n);
#endif // __NVCC__
    return _data[i];
  }

  HOST DEVICE
  T& operator ()(unsigned i)
  {
#ifndef __NVCC__
    assert(i < _m * _n);
#endif // __NVCC__
    return _data[i];
  }

  HOST DEVICE
  operator const T*() const
  {
    return _data;
  }

  HOST DEVICE
  operator T*()
  {
    return _data;
  }

private:
  unsigned _m{};
  unsigned _n{};
  T* _data{};

}; // Matrix

template <typename T> using host_Matrix = Matrix<T>;
template <typename T> using cuda_Matrix = Matrix<T, cg::cuda::ArrayAllocator>;

#endif  // __Matrix_h
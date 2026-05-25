#include "Matrix.h"

template <typename T, unsigned SIZE>
class Submatrix
{
public:
  DEVICE
  Submatrix(const cuda_Matrix<T>& m, unsigned blockRow, unsigned blockCol):
    _n{m.n()}
  {
    _data = (const T*)m + SIZE * (blockRow * _n + blockCol);
  }

  DEVICE
  const T& operator ()(unsigned i, unsigned j) const
  {
    return _data[i * _n + j];
  }

private:
  unsigned _n;
  const T* _data;

}; // Submatrix

template <typename T, unsigned BLOCK_SIZE>
__global__ void
mulMatrixFastKernel(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  unsigned i = blockIdx.y * BLOCK_SIZE + threadIdx.y;
  unsigned j = blockIdx.x * BLOCK_SIZE + threadIdx.x;

//  if (i >= a.m() || j >= b.n())
//    return;

  const auto row = threadIdx.y;
  const auto col = threadIdx.x;
  const auto nsubs = (a.n() - 1) / BLOCK_SIZE + 1;
  const auto delta = nsubs * BLOCK_SIZE - a.n();
  T s{0.0f};

  for (unsigned subIdx = 0; subIdx < nsubs;)
  {
    Submatrix<T, BLOCK_SIZE> aSub{a, blockIdx.y, subIdx};
    Submatrix<T, BLOCK_SIZE> bSub{b, subIdx, blockIdx.x};
    __shared__ T aS[BLOCK_SIZE][BLOCK_SIZE];
    __shared__ T bS[BLOCK_SIZE][BLOCK_SIZE];

    if (i < a.m())
      aS[row][col] = aSub(row, col);
    if (j < b.n())
      bS[row][col] = bSub(row, col);
    __syncthreads();

    const auto n = ++subIdx < nsubs ? BLOCK_SIZE : BLOCK_SIZE - delta;

    for (unsigned k = 0; k < n; ++k)
      s += aS[row][k] * bS[k][col];
    __syncthreads();
  }
  if (i < a.m() && j < b.n())
    c(i, j) = s;
}

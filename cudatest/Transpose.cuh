#include "Matrix.h"
#include "Misc.h"

template <typename T>
void
transpose(host_Matrix<T>& b, const host_Matrix<T>& a)
{
  for (unsigned i = 0; i < b.m(); ++i)
    for (unsigned j = 0; j < b.n(); ++j)
      b(i, j) = a(j, i);
}

template <typename T>
__global__ void
transposeKernel(cuda_Matrix<T> b, const cuda_Matrix<T> a)
{
  unsigned i = blockIdx.y * blockDim.y + threadIdx.y;
  unsigned j = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= b.m() || j >= b.n())
    return;
  b(i, j) = a(j, i);
}

template <typename T, unsigned BLOCK_SIZE>
__global__ void
transposeFastKernel(cuda_Matrix<T> b, const cuda_Matrix<T> a)
{
  __shared__ T aS[BLOCK_SIZE][BLOCK_SIZE + 1];

  unsigned i = blockIdx.x * BLOCK_SIZE + threadIdx.y;
  unsigned j = blockIdx.y * BLOCK_SIZE + threadIdx.x;

  if (i < a.m() && j < a.n())
    aS[threadIdx.x][threadIdx.y] = a(i, j);
  __syncthreads();
  i = blockIdx.y * BLOCK_SIZE + threadIdx.y;
  j = blockIdx.x * BLOCK_SIZE + threadIdx.x;
  if (i < b.m() && j < b.n())
    b(i, j) = aS[threadIdx.y][threadIdx.x];
}

template <typename T, unsigned BLOCK_SIZE, bool USE_SHARED_MEM>
inline void
cuda_Transpose(cuda_Matrix<T>& b, const cuda_Matrix<T> a)
{
  dim3 blockDim{BLOCK_SIZE, BLOCK_SIZE};
  const auto GRID_W = (b.n() - 1) / BLOCK_SIZE + 1;
  const auto GRID_H = (b.m() - 1) / BLOCK_SIZE + 1;
  dim3 gridDim{GRID_W, GRID_H};

  if constexpr (USE_SHARED_MEM)
    transposeFastKernel<T, BLOCK_SIZE><<<gridDim, blockDim>>>(b, a);
  else
    transposeKernel<<<gridDim, blockDim>>>(b, a);
}


template <typename T, bool USE_SHARED_MEM = true>
void
transposeTest(const unsigned m, const unsigned n)
{
  using host_mat = host_Matrix<T>;
  using cuda_mat = cuda_Matrix<T>;

  // allocate host memory
  auto hA = host_mat::New(m, n);
  auto hB = host_mat::New(n, m);

  // initialize input data
  for (unsigned i = 0; i < m; ++i)
    for (unsigned j = 0; j < n; ++j)
      vrand(hA(i, j));
  // allocate device memory
  auto dA = cuda_mat::New(m, n);
  auto dB = cuda_mat::New(n, m);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, m * n);
  stats.h2d = timer.lap();

  constexpr unsigned BLOCK_SIZE = 16;

  // launch the kernel
  cuda_Transpose<T, BLOCK_SIZE, USE_SHARED_MEM>(dB, dA);
  cg::checkLastCudaError("**Transpose test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hB, dB, m * n);
  stats.d2h = timer.lap();

  // check the result
  auto rB = host_mat::New(n, m);

  timer.reset();
  timer.start();
  transpose(rB, hA);
  stats.cpu = timer.lap();

  bool passed = true;

  for (unsigned i = 0, k = 0; i < m; ++i)
    for (unsigned j = 0; j < n; ++j, ++k)
      if (!isNull(hB(k), rB(k), 1e-6f))
      {
        printf("Transpose test failed (%d,%d)\n", i, j);
        passed = false;
        break;
      }
  // delete device memory
  dB.destroy();
  dA.destroy();
  // free host memory
  rB.destroy();
  hB.destroy();
  hA.destroy();
  if (passed)
  {
    printf("Transpose test passed (mxn=%d)\n", m * n);
    stats.print();
  }
  putchar('\n');
}

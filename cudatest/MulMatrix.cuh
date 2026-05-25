#include "Misc.h"
#include "MulMatrixCG.cuh"

template <typename T>
void
mulMatrix(host_Matrix<T>& c, const host_Matrix<T>& a, const host_Matrix<T>& b)
{
  for (unsigned i = 0; i < a.m(); ++i)
    for (unsigned j = 0; j < b.n(); ++j)
    {
      T s;

      setNull(s);
      for (unsigned k = 0; k < a.n(); ++k)
        s += a(i, k) * b(k, j);
      c(i, j) = s;
    }
}

template <typename T>
__global__ void
mulMatrixKernel(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  unsigned i = blockIdx.y * blockDim.y + threadIdx.y;
  unsigned j = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= a.m() || j >= b.n())
    return;

  T s;

  setNull(s);
  for (unsigned k = 0; k < a.n(); k++)
    s += a(i, k) * b(k, j);
  c(i, j) = s;
}

enum class MulKernel { NAIVE, FAST, CG, CG_FAST };

template <typename T, unsigned BLOCK_SIZE, MulKernel kernel>
inline void
cuda_MulMatrix(cuda_Matrix<T>& c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  if constexpr (kernel == MulKernel::CG)
  {
    mulMatrixCG<T, BLOCK_SIZE, false>(c, a, b);
    return;
  }
  if constexpr (kernel == MulKernel::CG_FAST)
  {
    mulMatrixCG<T, BLOCK_SIZE>(c, a, b);
    return;
  }

  dim3 blockDim{BLOCK_SIZE, BLOCK_SIZE};
  const unsigned GRID_W = (c.n() - 1) / BLOCK_SIZE + 1;
  const unsigned GRID_H = (c.m() - 1) / BLOCK_SIZE + 1;
  dim3 gridDim{GRID_W, GRID_H};

  if constexpr (kernel == MulKernel::FAST)
    mulMatrixFastKernel<T, BLOCK_SIZE><<<gridDim, blockDim>>>(c, a, b);
  else
    mulMatrixKernel<<<gridDim, blockDim>>>(c, a, b);
}

template <typename T, MulKernel kernel = MulKernel::FAST>
void
mulMatrixTest(const unsigned m, const unsigned n)
{
  using host_mat = host_Matrix<T>;
  using cuda_mat = cuda_Matrix<T>;

  // allocate host memory
  auto hA = host_mat::New(m, n);
  auto hB = host_mat::New(n, m);
  auto hC = host_mat::New(m, m);

  // initialize input data
  for (unsigned i = 0; i < m; ++i)
    for (unsigned j = 0; j < n; ++j)
    {
      vrand(hA(i, j));
      vrand(hB(j, i));
    }

  // allocate device memory
  auto dA = cuda_mat::New(m, n);
  auto dB = cuda_mat::New(n, m);
  auto dC = cuda_mat::New(m, m);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, m * n);
  cg::cuda::copyToDevice<T>(dB, hB, n * m);
  stats.h2d = timer.lap();

  constexpr unsigned BLOCK_SIZE = 16;

  // launch the kernel
  cuda_MulMatrix<T, BLOCK_SIZE, kernel>(dC, dA, dB);
  cg::checkLastCudaError("**Mul matrix test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hC, dC, m * m);
  stats.d2h = timer.lap();

  // check the result
  auto rC = host_mat::New(m, m);

  timer.reset();
  timer.start();
  mulMatrix(rC, hA, hB);
  stats.cpu = timer.lap();

  auto d2 = dif((const T*)rC, (const T*)hC, m * m);

  // free device memory
  dC.destroy();
  dB.destroy();
  dA.destroy();
  // free host memory
  rC.destroy();
  hC.destroy();
  hB.destroy();
  hA.destroy();
  printf("**Mul matrix test %s (m=%d n=%d dif=%f)\n",
    d2 <= 1e-6 ? "passed" : "failed",
    m,
    n,
    d2);
  stats.print();
  putchar('\n');
}

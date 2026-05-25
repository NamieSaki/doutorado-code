#include "Matrix.h"
#include "Misc.h"

template <typename T>
void
addMatrix(host_Matrix<T>& c, const host_Matrix<T>& a, const host_Matrix<T>& b)
{
  for (unsigned i = 0; i < c.m(); ++i)
    for (unsigned j = 0; j < c.n(); ++j)
      c(i, j) = a(i, j) + b(i, j);
}

template <typename T>
__global__ void
addMatrixKernel(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  unsigned i = blockIdx.y * blockDim.y + threadIdx.y;
  unsigned j = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= c.m() || j >= c.n())
    return;
  c(i, j) = a(i, j) + b(i, j);
}

template <typename T>
void
addMatrixTest(const unsigned m, const unsigned n)
{
  using host_mat = host_Matrix<T>;
  using cuda_mat = cuda_Matrix<T>;

  // allocate host memory
  auto hA = host_mat::New(m, n);
  auto hB = host_mat::New(m, n);
  auto hC = host_mat::New(m, n);

  // initialize input data
  for (unsigned i = 0; i < m; ++i)
    for (unsigned j = 0; j < n; ++j)
    {
      vrand(hA(i, j));
      vrand(hB(i, j));
    }
  // allocate device memory
  auto dA = cuda_mat::New(m, n);
  auto dB = cuda_mat::New(m, n);
  auto dC = cuda_mat::New(m, n);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, m * n);
  cg::cuda::copyToDevice<T>(dB, hB, m * n);
  stats.h2d = timer.lap();

  // launch the kernel
  constexpr unsigned BLOCK_SIZE = 16;
  dim3 blockDim{BLOCK_SIZE, BLOCK_SIZE};
  const unsigned GRID_W = (n - 1) / BLOCK_SIZE + 1;
  const unsigned GRID_H = (m - 1) / BLOCK_SIZE + 1;
  dim3 gridDim{GRID_W, GRID_H};

  addMatrixKernel<<<gridDim, blockDim>>>(dC, dA, dB);
  cg::checkLastCudaError("**Add matrix test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hC, dC, m * n);
  stats.d2h = timer.lap();

  // check the result
  auto rC = host_mat::New(m, n);

  timer.reset();
  timer.start();
  addMatrix(rC, hA, hB);
  stats.cpu = timer.lap();

  bool passed = true;

  for (unsigned i = 0; i < m; ++i)
    for (unsigned j = 0; j < n; ++j)
      if (!isNull(hC(i, j), rC(i, j), 1e-6f))
    {
      printf("Add matrix test failed (%d,%d)\n", i, j);
      passed = false;
      break;
    }
  // delete device memory
  dC.destroy();
  dB.destroy();
  dA.destroy();
  // free host memory
  rC.destroy();
  hC.destroy();
  hB.destroy();
  hA.destroy();
  if (passed)
  {
    printf("Add matrix test passed (mxn=%d)\n", m * n);
    stats.print();
  }
  putchar('\n');
}

#include "Misc.h"

template <typename T>
void
addVector(T* c, const T* a, const T* b, int n)
{
  for (unsigned i = 0; i < n; ++i)
    c[i] = a[i] + b[i];
}

template <typename T>
__global__ void
addVectorKernel(T* c, const T* a, const T* b, int n)
{
  unsigned i = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= n)
    return;
  c[i] = a[i] + b[i];
}

template <typename T>
void
addVectorTest(const unsigned n)
{
  // allocate host memory
  auto hA = new T[n];
  auto hB = new T[n];
  auto hC = new T[n];

  // initialize input data
  for (unsigned i = 0; i < n; ++i)
  {
    vrand(hA[i]);
    vrand(hB[i]);
  }

  T* dA;
  T* dB;
  T* dC;

  // allocate device memory
  cg::cuda::allocate<T>(dA, n);
  cg::cuda::allocate<T>(dB, n);
  cg::cuda::allocate<T>(dC, n);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, n);
  cg::cuda::copyToDevice<T>(dB, hB, n);
  stats.h2d = timer.lap();

  // launch the kernel
  constexpr unsigned BLOCK_SIZE = 256;
  const unsigned GRID_SIZE = (n - 1) / BLOCK_SIZE + 1;

  addVectorKernel<<<GRID_SIZE, BLOCK_SIZE>>>(dC, dA, dB, n);
  cg::checkLastCudaError("**Add vector test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hC, dC, n);
  stats.d2h = timer.lap();

  // check the result
  auto rC = new T[n];

  timer.reset();
  timer.start();
  addVector(rC, hA, hB, n);
  stats.cpu = timer.lap();

  bool passed = true;

  for (unsigned i = 0; i < n; ++i)
    if (!isNull(hC[i], rC[i], 1e-6f))
    {
      printf("Add vector test failed (%d)\n", i);
      passed = false;
      break;
    }
  // delete device memory
  cg::cuda::free(dA);
  cg::cuda::free(dB);
  cg::cuda::free(dC);
  // free host memory
  delete []rC;
  delete []hA;
  delete []hB;
  delete []hC;
  if (passed)
  {
    printf("Add vector test passed (n=%d)\n", n);
    stats.print();
  }
  putchar('\n');
}

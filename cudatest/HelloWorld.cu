#include "Misc.h"

void
addVector(float* c, const float* a, const float* b, int n)
{
  for (int i = 0; i < n; ++i)
    c[i] = a[i] + b[i];
}

__global__ void
addVectorKernel(float* c, const float* a, const float* b, int n)
{
  int i = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= n)
    return;
  c[i] = a[i] + b[i];
}

void
helloWorld(const int n)
{

  // allocate host memory
  auto hA = new float[n];
  auto hB = new float[n];
  auto hC = new float[n];

  // initialize input data
  for (int i = 0; i < n; ++i)
  {
    vrand(hA[i]);
    vrand(hB[i]);
  }

  float* dA;
  float* dB;
  float* dC;

  // allocate device memory
  cudaMalloc((void**)&dA, n * sizeof(float));
  cudaMalloc((void**)&dB, n * sizeof(float));
  cudaMalloc((void**)&dC, n * sizeof(float));

  // copy input data from host to device
  cudaMemcpy((void*)dA, (const void*)hA, n * sizeof(float), cudaMemcpyHostToDevice);
  cudaMemcpy((void*)dB, (const void*)hB, n * sizeof(float), cudaMemcpyHostToDevice);

  // launch the kernel
  constexpr int BLOCK_SIZE = 256;
  const int GRID_SIZE = (n - 1) / BLOCK_SIZE + 1;

  addVectorKernel<<<GRID_SIZE, BLOCK_SIZE>>>(dC, dA, dB, n);

  // copy output data from device to host
  cudaMemcpy((void*)hC, (const void*)dC, n * sizeof(float), cudaMemcpyDeviceToHost);

  // check the result
  auto rC = new float[n];
  auto passed = true;

  addVector(rC, hA, hB, n);
  for (int i = 0; i < n; ++i)
    if (fabs(hC[i] - rC[i]) >= 1e-6f)
    {
      printf("Add vector test failed (%d)\n", i);
      passed = false;
      break;
    }
  if (passed)
    printf("Add vector test passed\n");

  // delete device memory
  cudaFree((void*)dA);
  cudaFree((void*)dB);
  cudaFree((void*)dC);

  // free host memory
  delete []rC;
  delete []hA;
  delete []hB;
  delete []hC;
}

int
main()
{
  // initialize the device
  int deviceCount;

  cudaGetDeviceCount(&deviceCount);
  if (deviceCount == 0)
  {
    puts("No devices supporting CUDA");
    return -1;
  }
  cudaSetDevice(0);

  helloWorld(64);
  helloWorld(1000000);
  puts("Press any key to exit...");
  getchar();

  // reset the device
  cudaDeviceReset();
}
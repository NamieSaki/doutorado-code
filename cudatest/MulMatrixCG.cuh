#include <cooperative_groups.h>
#include "MulMatrixFast.cuh"

namespace ct = cooperative_groups;

template <typename T>
HOST DEVICE inline T
iceil(T a, T b)
{
  return (a - 1) / b + 1;
}

template <typename T, unsigned BLOCK_SIZE>
__global__ void mulMatrixCGKernel(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  auto maxBlocks = iceil(c.size(), BLOCK_SIZE);
  auto blockDimX = iceil(c.n(), BLOCK_SIZE);
  auto block = ct::this_thread_block();
  auto gridDimX = ct::this_grid().group_dim().x;

  for (auto index = block.group_index().x;
    index < maxBlocks;
    index += gridDimX)
  {
    auto blockIdxY = index / blockDimX;
    auto blockIdxX = index % blockDimX;
    auto i = blockIdxY * BLOCK_SIZE + block.thread_index().y;
    auto j = blockIdxX * BLOCK_SIZE + block.thread_index().x;

    if (i >= a.m() || j >= b.n())
      continue;

    T s;

    setNull(s);
    for (unsigned k = 0; k < a.n(); ++k)
      s += a(i, k) * b(k, j);
    c(i, j) = s;
  }
}

template <typename T, unsigned BLOCK_SIZE>
__global__ void mulMatrixCGFastKernel(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  const auto maxBlocks = iceil(c.size(), BLOCK_SIZE);
  const auto blockDimX = iceil(c.n(), BLOCK_SIZE);
  const auto nsubs = iceil(a.n(), BLOCK_SIZE);
  const auto delta = nsubs * BLOCK_SIZE - a.n();
  const auto block = ct::this_thread_block();
  const auto row = block.thread_index().y;
  const auto col = block.thread_index().x;
  const auto gridDimX = ct::this_grid().group_dim().x;

  for (auto index = block.group_index().x;
    index < maxBlocks;
    index += gridDimX)
  {
    auto blockIdxY = index / blockDimX;
    auto blockIdxX = index % blockDimX;
    auto i = blockIdxY * BLOCK_SIZE + row;
    auto j = blockIdxX * BLOCK_SIZE + col;
    T s;

    setNull(s);
    for (unsigned subIdx = 0; subIdx < nsubs;)
    {
      Submatrix<T, BLOCK_SIZE> aSub{a, blockIdxY, subIdx};
      Submatrix<T, BLOCK_SIZE> bSub{b, subIdx, blockIdxX};
      __shared__ T aS[BLOCK_SIZE][BLOCK_SIZE];
      __shared__ T bS[BLOCK_SIZE][BLOCK_SIZE];

      if (i < a.m())
        aS[row][col] = aSub(row, col);
      if (j < b.n())
        bS[row][col] = bSub(row, col);
      block.sync();

      const auto n = ++subIdx < nsubs ? BLOCK_SIZE : BLOCK_SIZE - delta;

      for (unsigned k = 0; k < n; ++k)
        s += aS[row][k] * bS[k][col];
      block.sync();
    }
    if (i < a.m() && j < b.n())
      c(i, j) = s;
  }
}

template <typename T, unsigned BLOCK_SIZE, bool SHARED_MEM = true>
void mulMatrixCG(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  auto device = cg::cuda::currentDevice();
  cudaDeviceProp deviceProp;

  cudaGetDeviceProperties(&deviceProp, device);
  assert(deviceProp.cooperativeLaunch);

  const auto kernel = SHARED_MEM ? mulMatrixCGFastKernel<T, BLOCK_SIZE> :
    mulMatrixCGKernel<T, BLOCK_SIZE>;
  int blocks;

  cudaOccupancyMaxActiveBlocksPerMultiprocessor(&blocks,
    kernel,
    BLOCK_SIZE * BLOCK_SIZE,
    0);
  printf("Blocks per SM:%d\n", blocks);
  blocks *= deviceProp.multiProcessorCount;

  const dim3 blockDim{BLOCK_SIZE, BLOCK_SIZE};
  const auto grid_w = int((c.n() - 1) / BLOCK_SIZE + 1);
  const auto grid_h = int((c.m() - 1) / BLOCK_SIZE + 1);
  auto maxBlocks = grid_w * grid_h;

  if (maxBlocks < blocks)
    blocks = maxBlocks;
  printf("Grid size:%d\n", blocks);

  void* args[]{(void*)&c, (void*)&a, (void*)&b};

  cudaLaunchCooperativeKernel(kernel,
    blocks,
    blockDim,
    args,
    0,
    nullptr);
}

/*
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
*/

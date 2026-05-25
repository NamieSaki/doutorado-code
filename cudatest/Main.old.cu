#include "utils/Stopwatch.h"
#include "Misc.h"

template <typename T, typename Allocator = cg::ArrayAllocator>
class Matrix
{
public:
  using type = Matrix<T, Allocator>;
  using value_type = T;

  static auto New(int m, int n)
  {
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
  const T& operator ()(int i, int j) const
  {
    return _data[i * _n + j];
  }

  HOST DEVICE
  T& operator ()(int i, int j)
  {
    return _data[i * _n + j];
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
  int _m{};
  int _n{};
  T* _data{};

}; // Matrix

template <typename T>
void
addVector(T* c, const T* a, const T* b, int n)
{
  for (int i = 0; i < n; ++i)
    c[i] = a[i] + b[i];
}

template <typename T>
__global__ void
addVectorKernel(T* c, const T* a, const T* b, int n)
{
  int i = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= n)
    return;
  c[i] = a[i] + b[i];
}

template <typename T>
void
addMatrix(Matrix<T>& c, const Matrix<T>& a, const Matrix<T>& b)
{
  for (int i = 0; i < c.m(); ++i)
    for (int j = 0; j < c.n(); ++j)
      c(i, j) = a(i, j) + b(i, j);
}

template <typename T> using cuda_Matrix = Matrix<T, cg::cuda::ArrayAllocator>;

template <typename T>
__global__ void
addMatrixKernel(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  int j = blockIdx.x * blockDim.x + threadIdx.x;
  int i = blockIdx.y * blockDim.y + threadIdx.y;

  if (j >= c.n() || i >= c.m())
    return;
  c(i, j) = a(i, j) + b(i, j);
}

float
dif(const float* gold, const float* data, int count)
{
  float err{};
  float ref{};

  for (int i = 0; i < count; ++i)
  {
    const auto& g = gold[i];

    err += cg::math::sqr(g - data[i]);
    ref += cg::math::sqr(g);
  }
  return sqrtf(err / ref);
}

template <typename T>
float
dif(const T* gold, const T* data, int count)
{
  float err{};
  float ref{};

  for (int i = 0; i < count; ++i)
  {
    const auto& g = gold[i];

    err += (g - data[i]).squaredNorm();
    ref += g.squaredNorm();
  }
  return sqrtf(err / ref);
}

struct Stats
{
  cg::Stopwatch::ms_time h2d;
  cg::Stopwatch::ms_time kernel;
  cg::Stopwatch::ms_time d2h;
  cg::Stopwatch::ms_time cpu;

  void print() const;

};

void
Stats::print() const
{
  auto gpu = h2d + kernel + d2h;

  std::cout << "Host to device: " << h2d << "ms\n";
  std::cout << "Kernel: " << kernel << "ms\n";
  std::cout << "Device to host: " << d2h << "ms\n";
  std::cout << "GPU: " << gpu << "ms\n";
  std::cout << "CPU: " << cpu << "ms\n";
  if (kernel > 0)
    std::cout << "Speedup: " <<
    double(cpu) / kernel << " (kernel) " <<
    double(cpu) / gpu << " (total)\n";
}

template <typename T>
void
addVectorTest(const int N)
{
  constexpr int BLOCK_SIZE = 256;

  // allocate host memory
  auto hA = new T[N];
  auto hB = new T[N];
  auto hC = new T[N];

  // initialize input data
  for (int i = 0; i < N; ++i)
  {
    vrand(hA[i]);
    vrand(hB[i]);
  }

  T* dA;
  T* dB;
  T* dC;

  // allocate device memory
  cg::cuda::allocate<T>(dA, N);
  cg::cuda::allocate<T>(dB, N);
  cg::cuda::allocate<T>(dC, N);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, N);
  cg::cuda::copyToDevice<T>(dB, hB, N);
  stats.h2d = timer.lap();

  const int GRID_SIZE = (N - 1) / BLOCK_SIZE + 1;

  // launch the kernel
  addVectorKernel<<<GRID_SIZE, BLOCK_SIZE>>>(dC, dA, dB, N);
  cg::checkLastCudaError("**Add vector test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hC, dC, N);
  stats.d2h = timer.lap();
  // check the result
  auto rC = new T[N];

  timer.reset();
  timer.start();
  addVector(rC, hA, hB, N);
  stats.cpu = timer.lap();

  auto d2 = dif(rC, hC, N);

  // free device memory
  cg::cuda::free(dC);
  cg::cuda::free(dB);
  cg::cuda::free(dA);
  // free host memory
  delete []rC;
  delete []hC;
  delete []hB;
  delete []hA;
  printf("**Add vector test %s (N=%d dif=%f)\n",
    d2 <= 1e-6 ? "PASSED" : "FAILED",
    N,
    d2);
  stats.print();
}

template <typename T>
void
addMatrixTest(const unsigned N)
{
  using mat = Matrix<T, cg::ArrayAllocator>;
  using cuda_mat = cuda_Matrix<T>;

  constexpr unsigned BLOCK_SIZE = 16;

  // allocate host memory
  auto hA = mat::New(N, N);
  auto hB = mat::New(N, N);
  auto hC = mat::New(N, N);

  // initialize input data
  for (unsigned i = 0; i < N; ++i)
    for (unsigned j = 0; j < N; ++j)
    {
      vrand(hA(i, j));
      vrand(hB(i, j));
    }

  // allocate device memory
  auto dA = cuda_mat::New(N, N);
  auto dB = cuda_mat::New(N, N);
  auto dC = cuda_mat::New(N, N);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, N * N);
  cg::cuda::copyToDevice<T>(dB, hB, N * N);
  stats.h2d = timer.lap();

  const unsigned GRID_SIZE = (N - 1) / BLOCK_SIZE + 1;
  dim3 blockDim{BLOCK_SIZE, BLOCK_SIZE};
  dim3 gridDim{GRID_SIZE, GRID_SIZE};

  // launch the kernel
  addMatrixKernel<<<gridDim, blockDim>>>(dC, dA, dB);
  cg::checkLastCudaError("**Add matrix test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hC, dC, N * N);
  stats.d2h = timer.lap();

  // check the result
  auto rC = mat::New(N, N);

  timer.reset();
  timer.start();
  addMatrix(rC, hA, hB);
  stats.cpu = timer.lap();

  auto d2 = dif((const T*)rC, (const T*)hC, N * N);

  // free device memory
  dC.destroy();
  dB.destroy();
  dA.destroy();
  // free host memory
  rC.destroy();
  hC.destroy();
  hB.destroy();
  hA.destroy();
  printf("**Add matrix test %s (N=%d dif=%f)\n",
    d2 <= 1e-6 ? "PASSED" : "FAILED",
    N,
    d2);
  stats.print();
}

template <typename T>
void
mulMatrix(Matrix<T>& c, const Matrix<T>& a, const Matrix<T>& b)
{
  for (int i = 0; i < a.m(); ++i)
    for (int j = 0; j < b.n(); ++j)
    {
      T s{0.0f};

      for (int k = 0; k < a.n(); ++k)
        s += a(i, k) * b(k, j);
      c(i, j) = s;
    } 
}

template <typename T>
__global__ void
mulMatrixKernel1(cuda_Matrix<T> c, 
  const cuda_Matrix<T> a, 
  const cuda_Matrix<T> b)
{
  int i = blockIdx.y * blockDim.y + threadIdx.y;
  int j = blockIdx.x * blockDim.x + threadIdx.x;

  if (i >= a.m() || j >= b.n())
    return;

  T s{0.0f};

  for (int k = 0; k < a.n(); k++)
    s += a(i, k) * b(k, j);
  c(i, j) = s;
}

template <typename T, int BLOCK_SIZE>
class Submatrix
{
public:
  DEVICE
  Submatrix(const cuda_Matrix<T>& m, int blockRow, int blockCol):
    _stride{m.n()}
    
  {
    _data = (const T*)m + BLOCK_SIZE * (blockRow * _stride + blockCol);
  }

  DEVICE
  const T& operator ()(int row, int col) const
  {
    return _data[row * _stride + col];
  }

private:
  int _stride;
  const T* _data;

}; // Submatrix

template <typename T, int BLOCK_SIZE>
__global__ void
mulMatrixKernel2(cuda_Matrix<T> c,
  const cuda_Matrix<T> a,
  const cuda_Matrix<T> b)
{
  unsigned i{blockIdx.y * BLOCK_SIZE + threadIdx.y};
  unsigned j{blockIdx.x * BLOCK_SIZE + threadIdx.x};

  if (i >= a.m() || j >= b.n())
    return;

  T sum{0.0f};
  const int ns{(a.n() - 1) / BLOCK_SIZE + 1};
  const auto row = threadIdx.y;
  const auto col = threadIdx.x;

  for (int s = 0; s < ns; ++s)
  {
    Submatrix<T, BLOCK_SIZE> aSub{a, (int)blockIdx.y, s};
    Submatrix<T, BLOCK_SIZE> bSub{b, s, (int)blockIdx.x};
    __shared__ T aS[BLOCK_SIZE][BLOCK_SIZE];
    __shared__ T bS[BLOCK_SIZE][BLOCK_SIZE];

    aS[row][col] = aSub(row, col);
    bS[row][col] = bSub(row, col);
    __syncthreads();
    for (int k = 0; k < BLOCK_SIZE; ++k)
      sum += aS[row][k] * bS[k][col];
    __syncthreads();
  }
  c(i, j) = sum;
}

template <typename T>
void
mulMatrixTest(const unsigned M, const unsigned N)
{
  using mat = Matrix<T, cg::ArrayAllocator>;
  using cuda_mat = cuda_Matrix<T>;

  constexpr unsigned BLOCK_SIZE = 16;

  // allocate host memory
  auto hA = mat::New(M, N);
  auto hB = mat::New(N, M);
  auto hC = mat::New(M, M);

  // initialize input data
  for (unsigned i = 0; i < M; ++i)
    for (unsigned j = 0; j < N; ++j)
    {
      vrand(hA(i, j));
      vrand(hB(j, i));
    }

  // allocate device memory
  auto dA = cuda_mat::New(M, N);
  auto dB = cuda_mat::New(N, M);
  auto dC = cuda_mat::New(M, M);

  Stats stats;
  cg::Stopwatch timer;

  timer.start();
  // copy input data from host to device
  cg::cuda::copyToDevice<T>(dA, hA, M * N);
  cg::cuda::copyToDevice<T>(dB, hB, N * M);
  stats.h2d = timer.lap();

  const unsigned GRID_SIZE = (M - 1) / BLOCK_SIZE + 1;
  dim3 blockDim{BLOCK_SIZE, BLOCK_SIZE};
  dim3 gridDim{GRID_SIZE, GRID_SIZE};

  // launch the kernel
  mulMatrixKernel2<T, BLOCK_SIZE><<<gridDim, blockDim>>>(dC, dA, dB);
  cg::checkLastCudaError("**Mul matrix test failed");
  stats.kernel = timer.lap();
  // copy output data from device to host
  cg::cuda::copyToHost<T>(hC, dC, M * M);
  stats.d2h = timer.lap();

  // check the result
  auto rC = mat::New(M, M);

  timer.reset();
  timer.start();
  mulMatrix(rC, hA, hB);
  stats.cpu = timer.lap();

  auto d2 = dif((const T*)rC, (const T*)hC, M * M);

  // free device memory
  dC.destroy();
  dB.destroy();
  dA.destroy();
  // free host memory
  rC.destroy();
  hC.destroy();
  hB.destroy();
  hA.destroy();
  printf("**Mul matrix test %s (M=%d N=%d dif=%f)\n",
    d2 <= 1e-6 ? "PASSED" : "FAILED",
    M,
    N,
    d2);
  stats.print();
}

int
main()
{
  using namespace cg;

  // set the device
  cuda::initialize();
  //addVectorTest<vec3f>(1024);
  //addVectorTest<vec4f>(1024);
  //addVectorTest<vec3f>(1024 * 1024);
  //addVectorTest<vec4f>(1024 * 1024);
  //addMatrixTest<vec3f>(32);
  //addMatrixTest<vec4f>(32);
  //addMatrixTest<vec3f>(1024);
  //addMatrixTest<vec4f>(1024);
  //addMatrixTest<vec3f>(2048);
  //addMatrixTest<vec4f>(2048);
 
  mulMatrixTest<vec4f>(32, 32);
  mulMatrixTest<vec4f>(1024, 1024);
  mulMatrixTest<vec4f>(2048, 2048);

  // reset the device
  cuda::reset();
  puts("Press any key to exit...");
  getchar();
  return 0;
}

/*
#include "geometry/Bounds3.h"
#include "core/SoA.h"
#include "CUDAHelper.h"
#include <vector>

using namespace cg;

using MyS = cuda::SoA<Bounds3f, vec3f>;

__constant__ typename MyS::Base c;

__global__ void
testSoA(Bounds3f *a, vec3f* b)
{
  auto i = threadIdx.x;

  b[i].set(float(i));
  a[i].inflate(b[i]);
  soa::get<0>(c, i) = a[i];
  soa::get<1>(c, i) = b[i];
}

inline void
test()
{
  using namespace cg;

  constexpr size_t n = 10;
  cuda::Buffer<Bounds3f> a{n};
  cuda::Buffer<vec3f> b{n};
  MyS temp{n};
  MyS dC = std::move(temp);

  cuda::copyToSymbol<typename MyS::Base>(&c, &dC, 1);
  testSoA<<<1, n>>>(a, b);
  checkLastCudaError("SoA test failed");

  std::vector<vec3f> hV(n);

  cuda::copyToHost<vec3f>(hV.data(), dC.template data<1>(), n);
  for (auto v : hV)
    v.print("");
}

int
main()
{
  cuda::initialize();
  test();
  cuda::reset();
  puts("Press any key to exit...");
  getchar();
  return 0;
}
*/

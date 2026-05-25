#include "geometry/Bounds3.h"
#include "CUDAArray.h"
#include <vector>

using MyS = cg::cuda::SoA<int, cg::Bounds3f, cg::vec3f>;

__constant__ typename MyS::Base c;

__global__ void
SoAKernel(cg::Bounds3f* a, cg::vec3f* b)
{
  auto i = threadIdx.x;

  b[i].set(float(i));
  a[i].inflate(b[i]);
  cg::soa::get<0>(c, i) = a[i];
  cg::soa::get<1>(c, i) = b[i];
}

inline void
SoATest()
{
  constexpr size_t n = 10;
  cg::cuda::Buffer<cg::Bounds3f> a{n};
  cg::cuda::Buffer<cg::vec3f> b{n};
  MyS temp{n};
  MyS dC = std::move(temp);

  cg::cuda::copyToSymbol<typename MyS::Base>(&c, &dC, 1);
  SoAKernel<<<1, n>>>(a, b);
  cg::checkLastCudaError("SoA test failed");

  std::vector<cg::vec3f> hV(n);

  cg::cuda::copyToHost<cg::vec3f>(hV.data(), dC.template data<1>(), n);
  for (auto v : hV)
    v.print("");
}

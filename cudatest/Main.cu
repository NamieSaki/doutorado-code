#include "AddVector.cuh"
#include "AddMatrix.cuh"
#include "MulMatrix.cuh"
#include "Transpose.cuh"
#include "ExSoA.cuh"

int
main()
{
  // initialize the device
  cg::cuda::initialize();
  //SoATest();
  /*
  puts("\nT=float");
  addVectorTest<float>(64);
  addVectorTest<float>(10000000);
  puts("\nT=vec2f");
  addVectorTest<cg::vec2f>(10000000);
  puts("\nT=vec3f");
  addVectorTest<cg::vec3f>(10000000);
  puts("\nT=vec4f");
  addVectorTest<cg::vec4f>(10000000);
  */
  /*
  puts("\nT=float");
  addMatrixTest<float>(1000, 10000);
  puts("\nT=vec2f");
  addMatrixTest<cg::vec2f>(1000, 10000);
  puts("\nT=vec3f");
  addMatrixTest<cg::vec3f>(1000, 10000);
  puts("\nT=vec4f");
  addMatrixTest<cg::vec4f>(1000, 10000);
  */
  puts("\nT=float");
  //mulMatrixTest<float>(1000, 1000);
  //mulMatrixTest<float, MulKernel::CG>(1000, 10000);
  //mulMatrixTest<float>(1000, 10000);
  //mulMatrixTest<float, MulKernel::NAIVE>(1000, 2000);
  //mulMatrixTest<float, MulKernel::CG_FAST>(1000, 2000);
  mulMatrixTest<float, MulKernel::NAIVE>(2000, 2000);
  mulMatrixTest<float, MulKernel::FAST>(2000, 2000);
  mulMatrixTest<float, MulKernel::CG>(2000, 2000);
  mulMatrixTest<float, MulKernel::CG_FAST>(2000, 2000);
  /*
  puts("\nT=vec2f");
  //mulMatrixTest<cg::vec2f>(1000, 1000);
  mulMatrixTest<cg::vec2f, MulKernel::NAIVE>(1000, 10000);
  mulMatrixTest<cg::vec2f>(1000, 10000);
  puts("\nT=vec3f");
  //mulMatrixTest<cg::vec3f>(1000, 1000);
  mulMatrixTest<cg::vec3f, MulKernel::NAIVE>(1000, 10000);
  mulMatrixTest<cg::vec3f>(1000, 10000);
  puts("\nT=vec4f");
  //mulMatrixTest<cg::vec4f>(1000, 1000);
  mulMatrixTest<cg::vec4f, MulKernel::NAIVE>(1000, 10000);
  mulMatrixTest<cg::vec4f>(1000, 10000);
  */
  /*
  puts("\nT=float");
  transposeTest<float, false>(1000, 10000);
  transposeTest<float>(1000, 10000);
  puts("\nT=vec2f");
  transposeTest<cg::vec2f, false>(1000, 10000);
  transposeTest<cg::vec2f>(1000, 10000);
  puts("\nT=vec3f");
  transposeTest<cg::vec3f, false>(1000, 10000);
  transposeTest<cg::vec3f>(1000, 10000);
  puts("\nT=vec4f");
  transposeTest<cg::vec4f, false>(1000, 10000);
  transposeTest<cg::vec4f>(1000, 10000);
  */
  puts("Press any key to exit...");
  getchar();

  // reset the device
  cg::cuda::reset();
}

#include "Misc.h"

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

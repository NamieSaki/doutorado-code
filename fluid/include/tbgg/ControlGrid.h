#ifndef __TBGGControlGrid_h
#define __TBGGControlGrid_h

#include "geometry/Grid2.h"
#include "geometry/Grid3.h"

namespace cg::tbgg
{ // begin namespace cg::tbgg

enum class CellType
{
  EMPTY,
  FLUID,
  SOLID
};


/////////////////////////////////////////////////////////////////////
//
// ControlGridBase: TBGG control grid base class
// ===============
template <int D, typename real>
class ControlGridBase: public RegionGrid<D, real, CellType>
{
public:
  using Base = cg::RegionGrid<D, real, CellType>;
  using bounds_type = typename Base::bounds_type;
  using CellId = typename Base::id_type;
  using CellIndex = typename Base::index_type;
  using InterfaceHandler = std::function<void(const CellIndex&, CellType)>;

  ControlGridBase(const bounds_type& bounds, const CellIndex& size):
    Base{bounds, size}
  {
    // do nothing
  }

  void clear()
  {
    auto& data = this->data();
    auto cellCount = this->length();

    for (CellId i = 0; i < cellCount; ++i)
      data[i] = CellType::EMPTY;
  }

}; // ControlGridBase

template <int D, typename real> class ControlGrid;


/////////////////////////////////////////////////////////////////////
//
// ControlGrid2: TBGG 2D control grid class
// ============
template <typename real>
class ControlGrid<2, real>: public ControlGridBase<2, real>
{
public:
  using Base = ControlGridBase<2, real>;
  using CellId = typename Base::CellId;
  using CellIndex = typename Base::CellIndex;
  using InterfaceHandler = typename Base::InterfaceHandler;

  using Base::ControlGridBase;

  void handleInterface(InterfaceHandler handler) const
  {
    CellIndex cidx;
    const auto& data = this->data();
    const auto w = this->size().x;
    const auto h = this->size().y;
    const auto d = w << 1;
    CellId id{};

    auto emptyInterface = [&](auto id) -> bool
    {
      if (cidx.x - 1 <  0 || data[id - 1] == CellType::FLUID)
        return true;
      if (cidx.x + 1 >= w || data[id + 1] == CellType::FLUID)
        return true;
      if (cidx.y - 1 <  0 || data[id - w] == CellType::FLUID)
        return true;
      if (cidx.y + 1 >= h || data[id + w] == CellType::FLUID)
        return true;
      return false;
    };
    auto fluidInterface = [&](auto id) -> bool
    {
      if (cidx.x - 1 <  0 || data[id - 1] != CellType::FLUID ||
          cidx.x - 2 <  0 || data[id - 2] != CellType::FLUID)
        return true;
      if (cidx.x + 1 >= w || data[id + 1] != CellType::FLUID ||
          cidx.x + 2 >= w || data[id + 2] != CellType::FLUID)
        return true;
      if (cidx.y - 1 <  0 || data[id - w] != CellType::FLUID ||
          cidx.y - 2 <  0 || data[id - d] != CellType::FLUID)
        return true;
      if (cidx.y + 1 >= h || data[id + w] != CellType::FLUID ||
          cidx.y + 2 >= h || data[id + d] != CellType::FLUID)
        return true;
      return false;
    };

    for (cidx.y = 0; cidx.y < h; ++cidx.y)
      for (cidx.x = 0; cidx.x < w; ++cidx.x, ++id)
      {
        auto ct = data[id];

        switch (ct)
        {
          case CellType::EMPTY:
            if (!emptyInterface(id)) 
              continue;
            break;
          case CellType::FLUID:
            if (!fluidInterface(id))
              continue;
        }
        handler(cidx, ct);
      }
  }

  // confirmar, se a cell eh vazia e tem 1 viz com fluido
  bool isEmptyInterface(CellIndex cidx, CellId id)
  {
      const auto& data = this->data();
      const auto w = this->size().x;
      const auto h = this->size().y;
      const auto d = w << 1;

      if (cidx.x - 1 >= 0 && data[id - 1] == CellType::FLUID)
          return true;
      if (cidx.x + 1 < w && data[id + 1] == CellType::FLUID)
          return true;
      if (cidx.y - 1 >= 0 && data[id - w] == CellType::FLUID)
          return true;
      if (cidx.y + 1 < h && data[id + w] == CellType::FLUID)
          return true;
      return false;
  }

  // se a cell eh vazia e de borda, e tiver viz fluido
  bool isSolidInterface(CellIndex cidx, CellId id)
  {
      const auto& data = this->data();
      const auto w = this->size().x;
      const auto h = this->size().y;
      const auto d = w << 1;

      if (cidx.x - 1 >= 0 && data[id - 1] == CellType::FLUID)
          return true;
      if (cidx.x + 1 < w && data[id + 1] == CellType::FLUID)
          return true;
      if (cidx.y - 1 >= 0 && data[id - w] == CellType::FLUID)
          return true;
      if (cidx.y + 1 < h && data[id + w] == CellType::FLUID)
          return true;
      return false;
  }

  bool isFluidInterface(CellIndex cidx, CellId id)
  {
      const auto& data = this->data();
      const auto w = this->size().x;
      const auto h = this->size().y;
      const auto d = w << 1;

      if (cidx.x - 1 < 0 || data[id - 1] != CellType::FLUID ||
          cidx.x - 2 < 0 || data[id - 2] != CellType::FLUID)
          return true;
      if (cidx.x + 1 >= w || data[id + 1] != CellType::FLUID ||
          cidx.x + 2 >= w || data[id + 2] != CellType::FLUID)
          return true;
      if (cidx.y - 1 < 0 || data[id - w] != CellType::FLUID ||
          cidx.y - 2 < 0 || data[id - d] != CellType::FLUID)
          return true;
      if (cidx.y + 1 >= h || data[id + w] != CellType::FLUID ||
          cidx.y + 2 >= h || data[id + d] != CellType::FLUID)
          return true;
      return false;
  }
}; // ControlGrid2


/////////////////////////////////////////////////////////////////////
//
// ControlGrid3: TBGG 3D control grid class
// ============
template <typename real>
class ControlGrid<3, real>: public ControlGridBase<3, real>
{
public:
  using Base = ControlGridBase<3, real>;
  using CellId = typename Base::CellId;
  using CellIndex = typename Base::CellIndex;
  using InterfaceHandler = typename Base::InterfaceHandler;

  using Base::ControlGridBase;

  void handleInterface(InterfaceHandler handler) const
  {
    // TODO
  }

}; // ControlGrid3

template <typename real> using ControlGrid2 = ControlGrid<2, real>;
template <typename real> using ControlGrid3 = ControlGrid<3, real>;

using ControlGrid2f = ControlGrid2<float>;
using ControlGrid2d = ControlGrid2<double>;
using ControlGrid3f = ControlGrid3<float>;
using ControlGrid3d = ControlGrid3<double>;

} // end namespace cg::tbgg

#endif // __TBGGControlGrid_h

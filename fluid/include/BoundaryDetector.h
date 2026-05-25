#ifndef __BoundaryDetector_h
#define __BoundaryDetector_h

#include "utils/Stopwatch.h"
#include <vector>
#include <algorithm> 
#include <cmath>

namespace cg::sim
{ // begin namespace cg::sim

template <int D, typename real, typename index_t> class PICSolver;

namespace pic
{ // begin namespace pic

struct BorderDetectorStats
{
Stopwatch::ms_time step0; // 0: looking for duplicates
Stopwatch::ms_time step1; // 1: viewpoint placement
Stopwatch::ms_time step2; // 2: visibility test
Stopwatch::ms_time total;

}; // PressureSolverStats

} // end namespace pic


/////////////////////////////////////////////////////////////////////
//
// BoundaryDetector: Particle system boundary detector class based on 
// Sandim et al. "Boundary Detection in Particle-based Fluids" from 
// 2016 and Oliveira's implementation of said detector.
// =================
template <int D, typename real, typename index_t>
class BoundaryDetector
{
public:
    using Solver = PICSolver<D, real, index_t>;
    using Grid = typename Solver::Grid;
    using Tree = typename Solver::Tree;
    using CellIterator = typename Tree::CellIterator;

    BoundaryDetector(Solver& solver) :
        _solver{ solver }
    {
        // do nothing
    }

    Stopwatch::ms_time execute();

private:
    using Traits = typename Solver::Traits;
    using PIDList = std::vector<index_t>;
    using PIDLList = std::vector<PIDList>;
//    using Viewpoints = typename Solver::Particles;
    

    Solver& _solver;
    PIDLList _pidLists;
    PIDList _viewpointsCells;


    void preProcessing();
    void viewpointPlacement();
    void visibilityTest();
    void exponentialFlip();
    void convexHull();
    void runMSInCell();


    bool cmpParticle(index_t pid1, index_t pid2);
}; // BoundaryDetector

template <int D, typename real, typename index_t>
inline void
BoundaryDetector<D, real, index_t>::preProcessing()
{
    auto& particles = _solver.particles();
    auto& fluidCells = _solver._fluidCells;
    auto nc = (int)fluidCells.size();
    constexpr auto eps = real{ 1e-5 };

    // para cada celula
    for (int i = 0; i < nc; ++i) 
    {
        PIDList auxList;
        // pegar todos os pontos na celula i
        for (auto pid : fluidCells[i].data())
            auxList.push_back(pid);
        // ordenar todos os pontos da celula i
        std::sort(auxList.begin(), auxList.end(), 
            [this](index_t pid1, index_t pid2) {return cmpParticle(pid1, pid2); });
        
        /*if (i == 0)
        {
            for (int j = 0; j < auxList.size(); ++j)
            {
                auto p = particles.position(auxList[j]);
                printf("pid %d : %lf %lf \n", auxList[j], p.x, p.y);
            }
        }*/

        int j = 0;
        int als = auxList.size();
        // para cada par consecutivo da lista, ver se eles estao proximos a ponto de 
        // considerar eles o mesmo ponto
        while (j < als - 1)
        {
            auto p1 = particles.position(auxList[j]);
            auto p2 = particles.position(auxList[j + 1]);

            if (p2.length() - p1.length() < eps &&
                std::abs(p2.x - p1.x) < eps &&
                std::abs(p2.y - p1.y) < eps)
            {
                auxList.erase(auxList.begin() + j + 1);
                j--;
                als--;
            }
            j++;
        }
           
        _pidLists.push_back(auxList);
     
    }


    /*for (int j = 0; j < _pidLists[0].size(); ++j)
    {
        auto p = particles.position(_pidLists[0][j]);
        printf("pid %d : %lf %lf \n", _pidLists[0][j], p.x, p.y);
    }
    printf("\n");*/

}

template <int D, typename real, typename index_t>
inline void
BoundaryDetector<D, real, index_t>::viewpointPlacement()
{
    using CellId = typename Grid::CellId;
    using CellType = tbgg::CellType;
    using CellIndex = typename Grid::CellIndex;

    auto grid = _solver._grid;

    CellIndex cidx;
    const auto w = grid->size().x;
    const auto h = grid->size().y;
    const auto d = w << 1;
    CellId id{};
   
    for (cidx.y = 0; cidx.y < h; ++cidx.y)
        for (cidx.x = 0; cidx.x < w; ++cidx.x, ++id)
        {
            auto ct = (*grid)[id];

            switch (ct)
            {
            case CellType::EMPTY:
                if (grid->isEmptyInterface(cidx, id))
                {
                    _viewpointsCells.push_back(grid->id(cidx));
                    continue;
                }
                break;
            case CellType::SOLID:
                if (grid->isSolidInterface(cidx, id))
                {
                    _viewpointsCells.push_back(grid->id(cidx));
                }
            case CellType::FLUID:
                // se eh celula de fluido com todos os viz de fluido
                if (!grid->isFluidInterface(cidx, id))
                {
                    // runMSInCell
                }
                break;
            }
        }
}

template <int D, typename real, typename index_t>
inline void
BoundaryDetector<D, real, index_t>::runMSInCell()
{

}

template <int D, typename real, typename index_t>
inline void
BoundaryDetector<D, real, index_t>::visibilityTest()
{
}

template <int D, typename real, typename index_t>
inline void
BoundaryDetector<D, real, index_t>::exponentialFlip()
{
}

template <int D, typename real, typename index_t>
inline void
BoundaryDetector<D, real, index_t>::convexHull()
{
}

template <int D, typename real, typename index_t>
Stopwatch::ms_time
BoundaryDetector<D, real, index_t>::execute()
{
    auto& log = _solver.log;
    pic::BorderDetectorStats s;
    Stopwatch timer;

    s.total = 0;
    // 0: looking for duplicates
    //  If there are multiple particles sharing the same coordinates, leave only
    //  one of them for boundary detection. Convex Hull will not work in the case
    //  of duplicates.
    log.printf("Eliminating particles occupying the same space....................... ");
    timer.start();
    preProcessing();
    s.total += s.step0 = timer.lap();
    log.printf("%g ms\n", s.step0);
    timer.reset();
    // 1.1 viewpoint placement: empty cells
    //  Position a viewpoint on every empty cell that has at least one fluid cell
    //  in its neighborhood.
    // 1.2 v.p.: cavity cells
    //  Position a viewpoint on empty pockets of radius w/2 (w is the size of a
    //  face of a fluid cell)
    log.printf("Viewpoint placement........................... ");
    timer.start();
    viewpointPlacement();
    s.total += s.step1 = timer.lap();
    log.printf("%g ms\n", s.step1);
    timer.reset();
    
    // 2: visibility test
    //  For each viewpoint Vi, get the exponential flipping of the area with 
    //  center in Vi and radius 2w and solve the convex hull for the inverted 
    //  area. The points that form the convex hull are marked as border particles.
    log.printf("Solving the visibility test.................... ");
    timer.start();
    visibilityTest();
    s.total += s.step2 = timer.lap();
    log.printf("%g ms\n", s.step2);
    return s.total;
}

template <int D, typename real, typename index_t>
inline bool
BoundaryDetector<D, real, index_t>::cmpParticle(index_t pid1, index_t pid2)
{
    auto& particles = _solver.particles();
    auto p1 = particles.position(pid1);
    auto p2 = particles.position(pid2);
    constexpr auto eps = real{ 1e-5 };

    //if (p1.x < p2.x)
    //    return true;
    //if (p1.y < p2.y)
    //    return true;
    //return false;
    if (p1.length() - p2.length() < eps)
        return true;
    return false;

}

} // end namespace cg::sim

#endif // __BoundaryDetector_h


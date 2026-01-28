#ifndef GEOMETRY_UTILS_HPP
#define GEOMETRY_UTILS_HPP

#include "Models.hpp"

namespace Core::Geometry
{

struct SeparatingLine
{
  bool valid;
  double a, b, c; // Ax + By + C = 0
};

/**
 * @brief Solves using single thread.
 */
SeparatingLine solveSequential (const std::vector<Point> &set_a,
                                const std::vector<Point> &set_b);

/**
 * @brief Solves using OpenMP parallelization.
 */
SeparatingLine solveParallel (const std::vector<Point> &set_a,
                              const std::vector<Point> &set_b);

}

#endif

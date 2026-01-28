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
[[nodiscard]] auto solveSequential (const std::vector<Point> &set_a,
                                const std::vector<Point> &set_b) -> SeparatingLine;

/**
 * @brief Solves using std::threads parallelization.
 */
[[nodiscard]] auto solveParallel (const std::vector<Point> &set_a,
                              const std::vector<Point> &set_b) -> SeparatingLine;

}

#endif

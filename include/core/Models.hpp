#ifndef MODELS_HPP
#define MODELS_HPP

#include <core/UniquePointWrap.hpp>
#include <nlohmann/json.hpp>
#include <vector>

namespace Core
{
/**
 * @brief Represents a 2D point in Cartesian coordinates.
 */
struct SetATag
{
};
struct SetBTag
{
};
struct Point
{
  double x;
  double y;

  // C++20 spaceship operator for easy comparison
  auto operator<=> (const Point &) const = default;
};

using SetA = UniqueTypeWrap<std::vector<Point>, SetATag>;
using SetB = UniqueTypeWrap<std::vector<Point>, SetBTag>;
/**
 * @brief Container for the two sets of points.
 */
struct ProblemData
{
  Core::SetA set_a;
  Core::SetB set_b;
};

// JSON Serialization Macros (nlohmann/json)
// This allows strict conversion between C++ structs and JSON files.
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE (Point, x, y)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE (ProblemData, set_a, set_b)
}

#endif // MODELS_HPP

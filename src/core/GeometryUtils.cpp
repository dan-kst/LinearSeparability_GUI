#include "core/GeometryUtils.hpp"
#include <algorithm>
#include <cmath>
#include <execution>
#include <iostream>
#include <omp.h>

namespace Core::Geometry
{

// Cross product of vectors OA and OB.
// Positive: left turn, Negative: right turn, Zero: collinear
[[nodiscard]] auto
crossProduct (const Point &o, const Point &a, const Point &b) -> double
{
  return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

// Monotone Chain Algorithm to find Convex Hull
[[nodiscard]] auto
getConvexHull (std::vector<Point> points) -> std::vector<Point>
{
  size_t n = points.size ();
  if (n <= 2)
    return points;

  // Sort points lexicographically
  std::ranges::sort (points.begin (), points.end (),
                     [] (const Point &a, const Point &b) {
                       return a.x < b.x || (a.x == b.x && a.y < b.y);
                     });

  std::vector<Point> hull;

  // Build lower hull
  for (int i = 0; i < n; ++i) // NOLINT
    {
      while (hull.size () >= 2
             && crossProduct (hull[hull.size () - 2], hull.back (), points[i])
                    <= 0)
        {
          hull.pop_back ();
        }
      hull.push_back (points[i]);
    }

  // Build upper hull
  size_t lowerSize = hull.size ();
  for (int i = n - 2; i >= 0; i--) // NOLINT
    {
      while (hull.size () > lowerSize
             && crossProduct (hull[hull.size () - 2], hull.back (), points[i])
                    <= 0)
        {
          hull.pop_back ();
        }
      hull.push_back (points[i]);
    }

  hull.pop_back (); // Remove duplicate point
  return hull;
}

// Separating Axis Theorem (SAT) check
// Returns true if a line separates the two convex polygons
[[nodiscard]] auto
areHullsSeparable (const std::vector<Point> &hullA,
                   const std::vector<Point> &hullB, SeparatingLine &out_line)
    -> bool
{
  // Projects a polygon onto a normal axis and finds min/max bounds
  auto getProjection = [] (const std::vector<Point> &poly, const Point &axis) {
    double min_v = std::numeric_limits<double>::max ();
    double max_v = std::numeric_limits<double>::lowest ();
    for (const auto &p : poly)
      {
        const double dot = p.x * axis.x + p.y * axis.y;
        if (dot < min_v)
          min_v = dot;
        if (dot > max_v)
          max_v = dot;
      }
    return std::make_pair (min_v, max_v);
  };

  // Checks the edges of a polygon to find a separating axis
  auto checkAxes = [&] (const std::vector<Point> &poly) -> bool {
    bool found = false;
    SeparatingLine local_line{ .valid = false, .a = 0, .b = 0, .c = 0 };

#pragma omp parallel for shared(found, local_line)
    for (size_t i = 0; i < poly.size (); ++i)
      {
        if (found)
          continue;

        const Point p1 = poly[i];
        const Point p2 = poly[(i + 1) % poly.size ()];

        // The potential separating axis is the normal to the edge
        const Point normal = { .x = -(p2.y - p1.y), .y = p2.x - p1.x };

        auto [min_a, max_a] = getProjection (hullA, normal);
        auto [min_b, max_b] = getProjection (hullB, normal);

        // A gap exists if the projections do not overlap
        if (max_a < min_b || max_b < min_a)
          {
#pragma omp critical
            {
              if (!found)
                {
                  found = true;
                  local_line.valid = true;
                  local_line.a = normal.x;
                  local_line.b = normal.y;
                  // C is the negative average of the boundary dots
                  local_line.c
                      = -((max_a < min_b) ? (max_a + min_b) : (max_b + min_a))
                        / 2.0;
                }
            }
          }
      }

    if (found)
      out_line = local_line;
    return found;
  };

  return checkAxes (hullA) || checkAxes (hullB);
}

[[nodiscard]] auto
solveSequential (const std::vector<Point> &set_a,
                 const std::vector<Point> &set_b) -> SeparatingLine
{
  if (set_a.empty () || set_b.empty ())
    return { .valid = false, .a = 0, .b = 0, .c = 0 };

  // 1. Compute Hulls
  auto hullA = getConvexHull (set_a);
  auto hullB = getConvexHull (set_b);

  // 2. Check Separation
  SeparatingLine line;
  if (areHullsSeparable (hullA, hullB, line))
    {
      return line;
    }

  return { .valid = false, .a = 0, .b = 0, .c = 0 };
}

[[nodiscard]] auto
solveParallel (const std::vector<Point> &set_a,
               const std::vector<Point> &set_b) -> SeparatingLine
{
  if (set_a.empty () || set_b.empty ())
    return { .valid = false, .a = 0, .b = 0, .c = 0 };

  std::vector<Point> hullA, hullB;

// Use OpenMP Sections to compute Hulls in parallel
// This assumes getting the hull is expensive (large N)
#pragma omp parallel sections
  {
#pragma omp section
    {
      hullA = getConvexHull (set_a);
    }
#pragma omp section
    {
      hullB = getConvexHull (set_b);
    }
  }

  // SAT check is fast relative to Hull usually, but could be parallelized
  // by checking edges in parallel loops if needed.
  // For this lab, the Hull calculation is the O(N log N) part we want to speed
  // up.

  SeparatingLine line;
  if (areHullsSeparable (hullA, hullB, line))
    {
      return line;
    }

  return { .valid = false, .a = 0, .b = 0, .c = 0 };
}

} // namespace Core::Geometry

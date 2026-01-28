#include "core/GeometryUtils.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
#include <vector>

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
  std::atomic<bool> found{ false };
  std::mutex resultMutex;
  SeparatingLine localLine{ .valid = false, .a = 0, .b = 0, .c = 0 };

  auto getProjection
      = [] (const std::vector<Point> &poly, const Point &axis) {
          double minV = std::numeric_limits<double>::max ();
          double maxV = std::numeric_limits<double>::lowest ();
          for (const auto &p : poly)
            {
              const double dot = p.x * axis.x + p.y * axis.y;
              minV = std::min (minV, dot);
              maxV = std::max (maxV, dot);
            }
          return std::make_pair (minV, maxV);
        };

  auto worker
      = [&] (const std::vector<Point> &poly, size_t start, size_t end) {
          for (size_t i = start;
               i < end && !found.load (std::memory_order_relaxed); ++i)
            {
              const Point p1 = poly[i];
              const Point p2 = poly[(i + 1) % poly.size ()];
              const Point normal = { .x = -(p2.y - p1.y), .y = p2.x - p1.x };

              auto [min_a, max_a] = getProjection (hullA, normal);
              auto [min_b, max_b] = getProjection (hullB, normal);

              if (max_a < min_b || max_b < min_a)
                {
                  std::lock_guard<std::mutex> lock (resultMutex);
                  if (!found)
                    {
                      found = true;
                      localLine = { .valid = true,
                                     .a = normal.x,
                                     .b = normal.y,
                                     .c = -((max_a < min_b) ? (max_a + min_b)
                                                            : (max_b + min_a))
                                          / 2.0 };
                    }
                }
            }
        };

  auto parallelCheck = [&] (const std::vector<Point> &poly) {
    size_t numThreads = std::thread::hardware_concurrency ();
    if (poly.size () < numThreads * 2)
      { // Heuristic for small polygons
        worker (poly, 0, poly.size ());
      }
    else
      {
        std::vector<std::jthread> threads;
        size_t chunkSize = poly.size () / numThreads;
        for (unsigned int i = 0; i < numThreads; ++i)
          {
            size_t start = i * chunkSize;
            size_t end
                = (i == numThreads - 1) ? poly.size () : start + chunkSize;
            threads.emplace_back (worker, std::ref (poly), start, end);
          }
      }
  };

  parallelCheck (hullA);
  if (!found)
    parallelCheck (hullB);

  if (found)
    out_line = localLine;
  return found;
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
  {
    std::jthread t1 ([&] { hullA = getConvexHull (set_a); });
    std::jthread t2 ([&] { hullB = getConvexHull (set_b); });
  } // Both threads joined here

  SeparatingLine line;
  if (areHullsSeparable (hullA, hullB, line))
    return line;

  return { .valid = false, .a = 0, .b = 0, .c = 0 };
}

} // namespace Core::Geometry

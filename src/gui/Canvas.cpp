#include "gui/Canvas.hpp"
#include <cmath>

Canvas::Canvas ()
{
  // Default constructors of SetA/SetB are now called automatically.
  // Explicitly set content width/height requests if needed.
  set_draw_func (sigc::mem_fun (*this, &Canvas::on_draw));
}

void
Canvas::set_data (const Core::SetA &a, const Core::SetB &b,
                  const Core::Geometry::SeparatingLine &line)
{
  m_set_a = a;
  m_set_b = b;
  m_line = line;
  queue_draw ();
}

void
Canvas::on_draw (const Cairo::RefPtr<Cairo::Context> &cr,
                 int width,  // NOLINT
                 int height) // NOLINT
{
  // 1. Background
  cr->set_source_rgb (0.95, 0.95, 0.95);
  cr->paint ();

  // Coordinate mapping helper
  double scaleX = width / 200.0;
  double scaleY = height / 200.0;
  double offsetX = width / 2.0;
  double offsetY = height / 2.0;

  auto mapX = [&] (double x) { return offsetX + x * scaleX; };
  auto mapY = [&] (double y) { return offsetY - y * scaleY; };

  auto draw_optimized = [&] (const std::vector<Core::Point> &points, double r,
                             double g, double b) {
    cr->set_source_rgb (r, g, b);

    // If we have 5M points, we only draw every 500th point.
    // This still gives a perfect visual representation of the density.
    size_t step = 1;
    if (points.size () > 10000)
      {
        step = points.size () / 10000;
      }

    for (size_t i = 0; i < points.size (); i += step)
      {
        const auto &p = points[i];
        cr->arc (mapX (p.x), mapY (p.y), 1.5, 0.0, 2.0 * M_PI);
        cr->fill ();
      }
  };

  draw_optimized (m_set_a.value, 0.2, 0.2, 0.8); // Blue
  draw_optimized (m_set_b.value, 0.8, 0.2, 0.2); // Red

  // 4. Draw Line if valid
  if (m_line.valid)
    {
      cr->set_source_rgb (0.0, 0.6, 0.0); // Green
      cr->set_line_width (2.0);

      // Ax + By + C = 0  =>  y = (-C - Ax) / B
      double x1 = -100;
      double y1 = (-m_line.c - m_line.a * x1) / m_line.b;
      double x2 = 100;
      double y2 = (-m_line.c - m_line.a * x2) / m_line.b;

      cr->move_to (mapX (x1), mapY (y1));
      cr->line_to (mapX (x2), mapY (y2));
      cr->stroke ();
    }
}

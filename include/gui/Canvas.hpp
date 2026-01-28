#ifndef CANVAS_HPP
#define CANVAS_HPP

#include "core/GeometryUtils.hpp"
#include "core/Models.hpp"
#include <gtkmm/drawingarea.h>

class Canvas : public Gtk::DrawingArea
{
  struct WidthTag
  {
  };
  struct HeightTag
  {
  };
  using Width = Core::UniqueTypeWrap<int, WidthTag>;
  using Height = Core::UniqueTypeWrap<int, HeightTag>;

public:
  Canvas ();
  void set_data (const Core::SetA &a, const Core::SetB &b,
                 const Core::Geometry::SeparatingLine &line);

private:
  void on_draw (const Cairo::RefPtr<Cairo::Context> &cr, int width, //NOLINT
                int height);

  Core::SetA m_set_a_;
  Core::SetB m_set_b_;
  Core::Geometry::SeparatingLine m_line_ = { .valid=false, .a=0, .b=0, .c=0 };
};

#endif

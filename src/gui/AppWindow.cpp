#include "gui/AppWindow.hpp"
#include <fstream>
#include <glibmm/main.h>
#include <gtkmm/adjustment.h>
#include <gtkmm/filechooserdialog.h>
#include <iostream>
#include <random>

AppWindow::AppWindow ()
    : m_spin_size (Gtk::Adjustment::create (1000, 10, 50000000, 1000, 10000)),
      m_spin_offset (Gtk::Adjustment::create (100, 0, 300, 5, 20)),
      m_spin_spread (Gtk::Adjustment::create (50, 1, 200, 5, 20))
{
  set_title ("Lab 5: Linear Separability (OpenMP)");
  set_default_size (800, 600);

  // Layout
  set_child (main_box_);

  // Toolbar
  controls_box_.set_margin (10);
  controls_box_.set_spacing (10);
  main_box_.append (controls_box_);

  controls_box_.append (m_spin_size);
  m_spin_size.set_tooltip_text ("Size");
  controls_box_.append (m_spin_offset);
  m_spin_offset.set_tooltip_text ("Offset");
  controls_box_.append (m_spin_spread);
  m_spin_spread.set_tooltip_text ("Spread");

  // Buttons
  m_btn_generate.set_label ("Generate Random");
  m_btn_generate.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_generate));
  controls_box_.append (m_btn_generate);

  m_btn_save.set_label ("Save JSON");
  m_btn_save.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_save));
  controls_box_.append (m_btn_save);

  m_btn_load.set_label ("Load JSON");
  m_btn_load.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_load));
  controls_box_.append (m_btn_load);

  auto sep = Gtk::make_managed<Gtk::Separator> (Gtk::Orientation::VERTICAL);
  controls_box_.append (*sep);

  m_chk_parallel.set_label ("Use OpenMP");
  controls_box_.append (m_chk_parallel);

  m_btn_solve.set_label ("Solve");
  m_btn_solve.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_solve));
  controls_box_.append (m_btn_solve);

  // Canvas
  m_canvas = Gtk::make_managed<Canvas> ();
  m_canvas->set_expand (true);
  main_box_.append (*m_canvas);

  // Status Bar
  m_lbl_status.set_label ("Ready");
  m_lbl_status.set_halign (Gtk::Align::START);
  m_lbl_status.set_margin (5);
  main_box_.append (m_lbl_status);
}

void
AppWindow::on_generate ()
{
  const int sizeN = m_spin_size.get_value_as_int ();
  const double offset = m_spin_offset.get_value ();
  const double spread = m_spin_spread.get_value ();

  std::random_device rd;
  std::mt19937 gen (rd ());
  std::uniform_real_distribution<> dis (-spread, spread);

  m_data.set_a->clear ();
  m_data.set_a->reserve (sizeN);
  m_data.set_b->clear ();
  m_data.set_b->reserve (sizeN);

  for (int i = 0; i < sizeN; ++i)
    m_data.set_a->push_back ({ dis (gen) - offset, dis (gen) - offset });
  for (int i = 0; i < sizeN; ++i)
    m_data.set_b->push_back ({ dis (gen) + offset, dis (gen) + offset });

  m_canvas->set_data (m_data.set_a, m_data.set_b,
                      { .valid = false, .a = 0, .b = 0, .c = 0 });
  m_lbl_status.set_label ("Generated " + std::to_string (sizeN)
                          + " points per set.");
}

void
AppWindow::on_save ()
{
  try
    {
      std::ofstream file ("data.json");
      // nlohmann::json now knows how to convert ProblemData (and its wrappers)
      // automatically
      nlohmann::json j = m_data;
      file << j.dump (4);
      m_lbl_status.set_label ("Saved to data.json");
    }
  catch (const std::exception &e)
    {
      m_lbl_status.set_label (std::string ("Save Error: ") + e.what ());
    }
}

void
AppWindow::on_load ()
{
  try
    {
      std::ifstream file ("data.json");
      if (!file.is_open ())
        throw std::runtime_error ("File not found");
      nlohmann::json j;
      file >> j;
      m_data = j.get<Core::ProblemData> ();
      m_canvas->set_data (m_data.set_a, m_data.set_b,
                          { .valid = false, .a = 0, .b = 0, .c = 0 });
      m_lbl_status.set_label ("Loaded data.json");
    }
  catch (const std::exception &e)
    {
      m_lbl_status.set_label (std::string ("Error: ") + e.what ());
    }
}

void
AppWindow::on_solve ()
{
  m_lbl_status.set_label ("Calculating...");

  // Force UI refresh before the freeze
  while (Glib::MainContext::get_default ()->iteration (false))
    ;

  bool useOmp = m_chk_parallel.get_active ();
  auto start = std::chrono::high_resolution_clock::now ();

  Core::Geometry::SeparatingLine result;
  if (useOmp)
    {
      result = Core::Geometry::solveParallel (m_data.set_a, m_data.set_b);
    }
  else
    {
      result = Core::Geometry::solveSequential (m_data.set_a, m_data.set_b);
    }

  auto end = std::chrono::high_resolution_clock::now ();
  std::chrono::duration<double> elapsed = end - start;

  m_canvas->set_data (m_data.set_a, m_data.set_b, result);

  std::string msg = (useOmp ? "OpenMP" : "Sequential");
  msg += " Time: " + std::to_string (elapsed.count ()) + "s. "
         + (result.valid ? "Separable." : "Not Separable.");
  m_lbl_status.set_label (msg);
}

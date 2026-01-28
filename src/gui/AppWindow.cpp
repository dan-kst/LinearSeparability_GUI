#include "gui/AppWindow.hpp"
#include <fstream>
#include <glibmm/main.h>
#include <gtkmm/adjustment.h>
#include <gtkmm/filechooserdialog.h>
#include <iostream>
#include <random>

AppWindow::AppWindow ()
    : m_spin_size_ (Gtk::Adjustment::create (1000, 10, 50000000, 1000, 10000)),
      m_spin_offset_ (Gtk::Adjustment::create (100, 0, 300, 5, 20)),
      m_spin_spread_ (Gtk::Adjustment::create (50, 1, 200, 5, 20))
{
  set_title ("Lab 6: Linear Separability (std::thread)");
  set_default_size (800, 600);

  // Layout
  set_child (main_box_);

  // Toolbar
  controls_box_.set_margin (10);
  controls_box_.set_spacing (10);
  main_box_.append (controls_box_);

  controls_box_.append (m_spin_size_);
  m_spin_size_.set_tooltip_text ("Size");
  controls_box_.append (m_spin_offset_);
  m_spin_offset_.set_tooltip_text ("Offset");
  controls_box_.append (m_spin_spread_);
  m_spin_spread_.set_tooltip_text ("Spread");

  // Buttons
  m_btn_generate_.set_label ("Generate Random");
  m_btn_generate_.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_generate));
  controls_box_.append (m_btn_generate_);

  m_btn_save_.set_label ("Save JSON");
  m_btn_save_.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_save));
  controls_box_.append (m_btn_save_);

  m_btn_load_.set_label ("Load JSON");
  m_btn_load_.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_load));
  controls_box_.append (m_btn_load_);

  auto sep = Gtk::make_managed<Gtk::Separator> (Gtk::Orientation::VERTICAL);
  controls_box_.append (*sep);

  m_chk_parallel_.set_label ("Use std::thread");
  controls_box_.append (m_chk_parallel_);

  m_btn_solve_.set_label ("Solve");
  m_btn_solve_.signal_clicked ().connect (
      sigc::mem_fun (*this, &AppWindow::on_solve));
  controls_box_.append (m_btn_solve_);

  // Canvas
  m_canvas_ = Gtk::make_managed<Canvas> ();
  m_canvas_->set_expand (true);
  main_box_.append (*m_canvas_);

  // Status Bar
  m_lbl_status_.set_label ("Ready");
  m_lbl_status_.set_halign (Gtk::Align::START);
  m_lbl_status_.set_margin (5);
  main_box_.append (m_lbl_status_);
}

void
AppWindow::on_generate ()
{
  const int sizeN = m_spin_size_.get_value_as_int ();
  const double offset = m_spin_offset_.get_value ();
  const double spread = m_spin_spread_.get_value ();

  std::random_device rd;
  std::mt19937 gen (rd ());
  std::uniform_real_distribution<> dis (-spread, spread);

  m_data_.set_a->clear ();
  m_data_.set_a->reserve (sizeN);
  m_data_.set_b->clear ();
  m_data_.set_b->reserve (sizeN);

  for (int i = 0; i < sizeN; ++i)
    m_data_.set_a->push_back ({ dis (gen) - offset, dis (gen) - offset });
  for (int i = 0; i < sizeN; ++i)
    m_data_.set_b->push_back ({ dis (gen) + offset, dis (gen) + offset });

  m_canvas_->set_data (m_data_.set_a, m_data_.set_b,
                      { .valid = false, .a = 0, .b = 0, .c = 0 });
  m_lbl_status_.set_label ("Generated " + std::to_string (sizeN)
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
      nlohmann::json j = m_data_;
      file << j.dump (4);
      m_lbl_status_.set_label ("Saved to data.json");
    }
  catch (const std::exception &e)
    {
      m_lbl_status_.set_label (std::string ("Save Error: ") + e.what ());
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
      m_data_ = j.get<Core::ProblemData> ();
      m_canvas_->set_data (m_data_.set_a, m_data_.set_b,
                          { .valid = false, .a = 0, .b = 0, .c = 0 });
      m_lbl_status_.set_label ("Loaded data.json");
    }
  catch (const std::exception &e)
    {
      m_lbl_status_.set_label (std::string ("Error: ") + e.what ());
    }
}

void
AppWindow::on_solve ()
{
  m_lbl_status_.set_label ("Calculating...");

  // Force UI refresh before the freeze
  while (Glib::MainContext::get_default ()->iteration (false))
    ;

  bool useThreads = m_chk_parallel_.get_active ();
  auto start = std::chrono::high_resolution_clock::now ();

  Core::Geometry::SeparatingLine result;
  if (useThreads)
    {
      result = Core::Geometry::solveParallel (m_data_.set_a, m_data_.set_b);
    }
  else
    {
      result = Core::Geometry::solveSequential (m_data_.set_a, m_data_.set_b);
    }

  auto end = std::chrono::high_resolution_clock::now ();
  std::chrono::duration<double> elapsed = end - start;

  m_canvas_->set_data (m_data_.set_a, m_data_.set_b, result);

  std::string msg = (useThreads ? "std::thread" : "Sequential");
  msg += " Time: " + std::to_string (elapsed.count ()) + "s. "
         + (result.valid ? "Separable." : "Not Separable.");
  m_lbl_status_.set_label (msg);
}

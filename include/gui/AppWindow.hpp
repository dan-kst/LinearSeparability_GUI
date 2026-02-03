#ifndef APPWINDOW_HPP
#define APPWINDOW_HPP

#include "core/Models.hpp"
#include "gui/Canvas.hpp"
#include <gtkmm/box.h>
#include <gtkmm/button.h>
#include <gtkmm/checkbutton.h>
#include <gtkmm/label.h>
#include <gtkmm/separator.h>
#include <gtkmm/spinbutton.h>
#include <gtkmm/window.h>

class AppWindow : public Gtk::Window
{
public:
  AppWindow ();

private:
  void on_generate ();
  void on_save ();
  void on_load ();
  void on_solve ();

  Gtk::Button m_btn_generate;
  Gtk::Button m_btn_save;
  Gtk::Button m_btn_load;
  Gtk::Button m_btn_solve;

  Gtk::CheckButton m_chk_parallel;

  Gtk::SpinButton m_spin_size;
  Gtk::SpinButton m_spin_offset;
  Gtk::SpinButton m_spin_spread;

  Gtk::Label m_lbl_status;
  Gtk::Box main_box_{ Gtk::Orientation::VERTICAL };
  Gtk::Box controls_box_{ Gtk::Orientation::HORIZONTAL };

  Canvas *m_canvas; // Managed by Gtk container
  Core::ProblemData m_data;
};

#endif

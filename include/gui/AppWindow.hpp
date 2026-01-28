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
  void on_generate ();  //NOLINT
  void on_save ();  //NOLINT
  void on_load ();  //NOLINT
  void on_solve (); //NOLINT

  Gtk::Button m_btn_generate_;
  Gtk::Button m_btn_save_;
  Gtk::Button m_btn_load_;
  Gtk::Button m_btn_solve_;

  Gtk::CheckButton m_chk_parallel_;

  Gtk::SpinButton m_spin_size_;
  Gtk::SpinButton m_spin_offset_;
  Gtk::SpinButton m_spin_spread_;

  Gtk::Label m_lbl_status_;
  Gtk::Box main_box_{ Gtk::Orientation::VERTICAL };
  Gtk::Box controls_box_{ Gtk::Orientation::HORIZONTAL };

  Canvas *m_canvas_; // Managed by Gtk container
  Core::ProblemData m_data_;
};

#endif

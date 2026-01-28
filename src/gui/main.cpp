#include "gui/AppWindow.hpp"
#include <gtkmm/application.h>

auto
main (int argc, char *argv[]) -> int
{
  // Create the application object
  auto app = Gtk::Application::create ("org.lab5.linear_separability");

  // Run the application
  return app->make_window_and_run<AppWindow> (argc, argv);
}

// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include <boost/shared_ptr.hpp>

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPushButton>
#include <QTimer>

#include "mysterymachine.h"
#include "mysterymachinekey.h"
#include "mysterymachinewidget.h"
#include "qtmysterymachinecanvas.h"
#include "qtmysterymachinewidget.h"
#include "qtsimmysterymachinemaindialog.h"
#include "qtsimmysterymachinemenudialog.h"
#include "simmysterymachinemenudialog.h"
#include "textcanvas.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_widget()
{
  const boost::shared_ptr<ribi::MysteryMachineWidget> w(new ribi::MysteryMachineWidget);
  //Turn the dials around, in both directions
  for (int i=0; i!=13; ++i)
  {
    for (const auto key: {
      ribi::MysteryMachineKey::back_clockwise, ribi::MysteryMachineKey::back_counter_clockwise,
      ribi::MysteryMachineKey::back_counter_clockwise, ribi::MysteryMachineKey::front_clockwise,
      ribi::MysteryMachineKey::front_counter_clockwise, ribi::MysteryMachineKey::front_counter_clockwise,
      ribi::MysteryMachineKey::toggle })
    {
      w->PressKey(key);
    }
  }
  //Click everywhere
  for (int y=0; y<400; y+=5)
  {
    for (int x=0; x<200; x+=5)
    {
      w->Click(x,y);
    }
  }
  check(w->ToTextCanvas() != nullptr, "Can create a text canvas");
  std::stringstream s;
  s << *w;
  check(!s.str().empty(), "Can be written to a stream");
  check(!ribi::MysteryMachineWidget::GetVersionHistory().empty(), "Version history");
  check(!ribi::MysteryMachine::GetVersionHistory().empty(), "Machine version history");
}

void test_menu_dialog()
{
  ribi::SimMysteryMachineMenuDialog d;
  check(d.Execute( { "SimMysteryMachine" } ) == 1, "No command-line version");
  check(d.Execute( { "SimMysteryMachine", "nonsense" } ) == 1, "No command-line version");
}

void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer;
  QObject::connect(timer, &QTimer::timeout,
    []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_canvas()
{
  ribi::QtMysteryMachineCanvas c;
  c.show();
  for (const Qt::Key key: { Qt::Key_Up, Qt::Key_W, Qt::Key_Down, Qt::Key_S, Qt::Key_U, Qt::Key_I,
    Qt::Key_O, Qt::Key_J, Qt::Key_K, Qt::Key_L, Qt::Key_Space, Qt::Key_Return, Qt::Key_A, Qt::Key_Escape })
  {
    press_key(c, key);
  }
  check(!c.isVisible(), "Escape closes the canvas");
}

void test_qt_widget()
{
  for (ribi::QtMysteryMachineWidget * const w: { new ribi::QtMysteryMachineWidget, new ribi::QtMysteryMachineWidget(300, 500) })
  {
    w->show();
    w->resize(250, 450);
    for (int y=0; y<450; y+=10)
    {
      for (int x=0; x<250; x+=10)
      {
        QMouseEvent e(QEvent::MouseButtonPress, QPointF(x, y), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(w, &e);
      }
    }
    w->grab();
    check(!ribi::QtMysteryMachineWidget::GetVersionHistory().empty(), "Version history");
    delete w;
  }
}

void test_qt_dialogs()
{
  {
    ribi::QtSimMysteryMachineMainDialog d;
    d.show();
  }
  ribi::QtSimMysteryMachineMenuDialog d;
  d.show();
  for (const std::string name: { "button_about", "button_instructions", "button_real", "button_start", "button_quit" })
  {
    d.findChild<QPushButton*>(name.c_str())->click();
  }
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_widget();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_canvas();
  test_qt_widget();
  test_qt_dialogs();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}

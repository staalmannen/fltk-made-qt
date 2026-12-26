// The default scheme draws with Qt's style and Qt's palette
// (qt/src/Fl_get_system_colors.cxx); a scheme the program picks stays FLTK's.
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/fl_draw.H>
#include <mq_style.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

static unsigned rgb(Fl_Color c) { return Fl::get_color(c) >> 8; }

int main(int argc, char **argv) {
  Fl_Window win(200, 100, "look");
  Fl_Button b(20, 20, 100, 30, "Button");
  win.end();
  win.show(argc, argv);
  Fl::get_system_colors();
  CHECK(rgb(FL_BACKGROUND_COLOR) == mq_style_palette(MQ_PALETTE_WINDOW));
  CHECK(rgb(FL_BACKGROUND2_COLOR) == mq_style_palette(MQ_PALETTE_BASE));
  CHECK(rgb(FL_FOREGROUND_COLOR) == mq_style_palette(MQ_PALETTE_WINDOW_TEXT));
  // FLTK's own up box has a light top edge and a dark bottom edge of FLTK's
  // grey ramp; Qt's is the style's, so the box function is ours
  Fl_Box_Draw_F *qt_up = Fl::get_boxtype(FL_UP_BOX);
  Fl::scheme("plastic");
  CHECK(Fl::get_boxtype(FL_UP_BOX) != qt_up);
  Fl::scheme("none");
  CHECK(Fl::get_boxtype(FL_UP_BOX) == qt_up);
  for (int i = 0; i < 20; i++) Fl::wait(0.02);
  printf("ok\n");
  return 0;
}

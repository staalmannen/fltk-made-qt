//
// FLTK's common dialogs run as Qt's (qt/src/fl_ask.cxx,
// qt/src/Fl_Color_Chooser.cxx): asked through FLTK's API, answered by the
// test script in Qt's dialog ("dialog <answer>", motif-on-qt's
// docs/testing.md), read back through FLTK's API.
//
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Color_Chooser.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)

int main() {
  setvbuf(stdout, NULL, _IONBF, 0);
  Fl_Window win(200, 100, "dialogs");
  win.show();
  Fl::flush();

  // fl_choice: the index of the button pressed, by its label
  fl_message_title("Choose");
  CHECK(fl_choice("Save changes to %s?", "Cancel", "Save", "Don't Save", "x.txt") == 2);
  CHECK(fl_choice("Again?", "&No", "&Yes", 0) == 1);
  // fl_choice_n: escaped is -1, fl_choice's 0
  CHECK(fl_choice_n("Escape me", "A", "B", 0) == -1);
  CHECK(fl_choice("Escape me", "A", "B", 0) == 0);
  // fl_message, fl_alert: one button
  fl_message("Hello");
  fl_alert("Careful");
  // fl_input, fl_password
  const char *t = fl_input("Name:", "x");
  CHECK(t && !strcmp(t, "Grace Hopper"));
  CHECK(!fl_password("Password:", ""));
  // fl_color_chooser
  uchar r = 1, g = 2, b = 3;
  CHECK(fl_color_chooser("Colour", r, g, b));
  printf("colour %d %d %d\n", r, g, b);
  CHECK(r == 0x12 && g == 0x34 && b == 0x56);
  double dr = 0, dg = 0, db = 0;
  CHECK(!fl_color_chooser("Colour", dr, dg, db));
  printf("ok\n");
  return 0;
}

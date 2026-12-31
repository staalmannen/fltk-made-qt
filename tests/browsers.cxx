// Fl_Browser as a Qt list view (qt/src/Fl_Browser_.cxx): a click on a row
// goes through FLTK's own Fl_Browser_::handle (hold browsers keep one line,
// a plain click in a multi browser selects only that line), hidden lines
// have no row, the callback sees a double click in Fl::event_clicks(), and
// subclasses (Fl_File_Browser) stay FLTK-drawn. Rows are clicked by number
// (the script's "click <list> row").
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Multi_Browser.H>
#include <FL/Fl_File_Browser.H>
#include <stdio.h>
#include <stdlib.h>

static Fl_Hold_Browser *hold;
static Fl_Multi_Browser *multi;
static int calls, dbl_line;

static void cb(Fl_Widget *w, void *) {
  calls++;
  if (w == hold && Fl::event_clicks()) dbl_line = hold->value();
}

static void check(void *) {
  int ok = hold->value() == 5 && dbl_line == 5 && multi->selected(4) && !multi->selected(2) && calls >= 4;
  printf("hold %d  double-click line %d  multi 2:%d 4:%d  calls %d\n", hold->value(), dbl_line,
         multi->selected(2), multi->selected(4), calls);
  printf(ok ? "ok\n" : "FAILED\n");
  fflush(stdout);
  exit(!ok);
}

int main(int argc, char **argv) {
  // hold rows: 0 "Bold", 1 separator, 2 "Line 4", 3 "Line 5" (line 2 hidden)
  setenv("MOTIFQT_SCRIPT", "wait 800; click Hold row 2; wait 150; click Hold row 3 double; wait 150;"
         " click Multi row 1; wait 150; click Multi row 3; wait 300; shot browsers.png", 0);
  Fl_Window win(640, 220, "browsers");
  hold = new Fl_Hold_Browser(10, 10, 200, 180, "Hold");
  hold->callback(cb);
  hold->add("@bBold first");
  hold->add("Hidden second");
  hold->add("@-");
  hold->add("@cLine 4, centred");
  hold->add("@C1Line 5, red");
  hold->hide(2);
  multi = new Fl_Multi_Browser(220, 10, 200, 180, "Multi");
  multi->callback(cb);
  for (int i = 1; i <= 15; i++) {
    char b[32];
    snprintf(b, sizeof b, "@iLine %d", i);
    multi->add(b);
  }
  Fl_File_Browser *files = new Fl_File_Browser(430, 10, 200, 180, "Files");
  files->load(".");
  win.end();
  win.show(argc, argv);
  Fl::add_timeout(3.0, check);
  return Fl::run();
}

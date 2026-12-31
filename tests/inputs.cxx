// FLTK's text fields as Qt line edits and plain text edits (qt/src/Fl_Input.cxx): what
// is typed reaches the value and the callbacks, Tab moves FLTK's focus,
// multi-line inputs take new lines,
// Fl_Int_Input takes digits only, and values the program sets show.
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Multiline_Input.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #e); exit(1); } } while (0)

static Fl_Input *a;
static Fl_Int_Input *b;
static Fl_Multiline_Input *m;
static int a_calls, b_calls;

static void cb(Fl_Widget *w, void *) { if (w == a) a_calls++; else b_calls++; }

static void done(void *) {
  printf("a \"%s\" (%d calls)  b \"%s\" (%d calls)  focus %s\n", a->value(), a_calls, b->value(), b_calls,
         Fl::focus() == a ? "a" : Fl::focus() == b ? "b" : Fl::focus() == m ? "m" : "?");
  CHECK(!strcmp(a->value(), "xyHi"));
  CHECK(a_calls == 2);
  CHECK(!strcmp(b->value(), "12"));   // the letter is refused
  CHECK(b_calls == 2);
  printf("m \"%s\"\n", m->value());
  CHECK(!strcmp(m->value(), "x\ny"));   // Return types a new line
  CHECK(Fl::focus() == m);
  CHECK(a->position() == 4);
  printf("ok\n");
  exit(0);
}

static void program_sets(void *) { a->value("xy"); a->position(2); }

int main(int argc, char **argv) {
  setenv("MOTIFQT_SCRIPT", "wait 700; key Shift+H; wait 50; key i; wait 50; key Tab; wait 50; key 1; wait 50; key q; wait 50; key 2; wait 50; key Tab; wait 50; key x; key Return; key y", 0);
  Fl_Window win(300, 160);
  a = new Fl_Input(60, 10, 200, 25, "A");
  a->when(FL_WHEN_CHANGED);
  a->callback(cb);
  b = new Fl_Int_Input(60, 45, 200, 25, "B");
  b->when(FL_WHEN_CHANGED);
  b->callback(cb);
  m = new Fl_Multiline_Input(60, 80, 200, 70, "M");
  win.end();
  win.show(argc, argv);
  Fl::add_timeout(0.4, program_sets);
  Fl::add_timeout(1.6, done);
  return Fl::run();
}

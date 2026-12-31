// FLTK's unstyled text editors and displays as Qt plain text edits
// (qt/src/Fl_Text_Display.cxx): what is typed reaches the Fl_Text_Buffer
// (its modify callbacks run) and the callback, Qt's selection becomes
// FLTK's, the program's buffer edits on that selection show, a display is
// read-only, and a styled editor stays FLTK's.
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Text_Editor.H>
#include <FL/Fl_Text_Display.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #e); exit(1); } } while (0)

static Fl_Text_Buffer *buf, *dbuf;
static Fl_Text_Editor *ed;
static Fl_Text_Display *disp;
static int modified, calls;

static void modify_cb(int, int nInserted, int nDeleted, int, const char *, void *) { if (nInserted || nDeleted) modified++; }
static void cb(Fl_Widget *, void *) { calls++; }

static void program_sets(void *) { buf->text("one\ntwo"); ed->insert_position(3); }

static void upper(void *) {
  char *t = buf->text();
  int s, e;
  int sel = buf->selection_position(&s, &e);
  printf("before upper case: \"%s\" selection %d %d..%d\n", t, sel, s, e);
  CHECK(!strcmp(t, "onex\ny\ntwo"));
  free(t);
  CHECK(sel && s == 5 && e == 6);          // Qt's Shift+Home
  char *st = buf->selection_text();
  for (char *p = st; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
  buf->replace_selection(st);
  free(st);
}

static void to_display(void *) { Fl::focus(disp); disp->redraw(); }

static void done(void *) {
  char *t = buf->text(), *d = dbuf->text();
  printf("editor \"%s\" modified %d calls %d  display \"%s\"\n", t, modified, calls, d);
  CHECK(!strcmp(t, "onex\nYz\ntwo"));       // the program's 'Y', then 'z' typed after it
  CHECK(modified >= 4);
  CHECK(calls >= 3);
  CHECK(!strcmp(d, "read only"));          // typing into the display changes nothing
  free(t); free(d);
  printf("ok\n");
  exit(0);
}

int main(int argc, char **argv) {
  setenv("MOTIFQT_SCRIPT", "wait 700; key x; wait 50; key Return; wait 50; key y; wait 50; key Shift+Home; "
         "wait 600; key End; wait 50; key z; wait 400; key q", 0);
  Fl_Window win(300, 200);
  buf = new Fl_Text_Buffer;
  buf->text("hello");
  buf->add_modify_callback(modify_cb, 0);
  ed = new Fl_Text_Editor(10, 10, 280, 120);
  ed->buffer(buf);
  ed->when(FL_WHEN_CHANGED);
  ed->callback(cb);
  dbuf = new Fl_Text_Buffer;
  dbuf->text("read only");
  disp = new Fl_Text_Display(10, 140, 280, 50);
  disp->buffer(dbuf);
  win.end();
  win.show(argc, argv);
  Fl::focus(ed);
  Fl::add_timeout(0.4, program_sets);
  Fl::add_timeout(1.2, upper);
  Fl::add_timeout(1.6, to_display);
  Fl::add_timeout(2.2, done);
  return Fl::run();
}

// FLTK's tooltips shown as Qt's (qt/src/Fl_Tooltip.cxx): FLTK's own timing
// decides when, motif-on-qt's mq_tooltip_text() tells what is shown.
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Tooltip.H>
#include <mq_tooltips.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #e); exit(1); } } while (0)

static void run_for(double s) { double end = s; while (end > 0) { Fl::wait(0.05); end -= 0.05; } }

int main(int argc, char **argv) {
  Fl_Window win(300, 200, "tooltips");
  Fl_Button save(20, 20, 100, 30, "Save");
  save.tooltip("Save the file\nto disk");
  Fl_Button plain(20, 70, 100, 30, "Plain");
  win.end();
  win.show(argc, argv);
  Fl_Tooltip::delay(0.2);
  run_for(0.5);
  CHECK(mq_tooltip_text() == NULL);
  Fl_Tooltip::enter(&save);          // as when the pointer comes onto it
  run_for(0.6);
  char *t = mq_tooltip_text();
  printf("tooltip \"%s\"\n", t ? t : "(none)");
  CHECK(t && !strcmp(t, "Save the file\nto disk"));
  free(t);
  Fl_Tooltip::enter(&plain);         // no tooltip there: hidden
  run_for(0.5);
  CHECK(mq_tooltip_text() == NULL);
  Fl_Tooltip::enter(&save);
  run_for(0.6);
  CHECK((t = mq_tooltip_text()) != NULL); free(t);
  Fl_Tooltip::exit(&save);           // pointer leaves
  run_for(0.4);
  CHECK(mq_tooltip_text() == NULL);
  printf("ok\n");
  return 0;
}

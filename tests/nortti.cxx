// Built with -fno-rtti, as dillo is: the program's own widget classes have
// no type information, so our overlays must not dynamic_cast them (a text
// field inside the program's group and scroll, the program's editor
// subclass, a menu with an RGB image).
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Text_Editor.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_RGB_Image.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #e); exit(1); } } while (0)

class MyGroup : public Fl_Group { public: MyGroup(int x, int y, int w, int h) : Fl_Group(x, y, w, h) {} };
class MyScroll : public Fl_Scroll { public: MyScroll(int x, int y, int w, int h) : Fl_Scroll(x, y, w, h) {} };
class MyEditor : public Fl_Text_Editor { public: MyEditor(int x, int y, int w, int h) : Fl_Text_Editor(x, y, w, h) {} };

static Fl_Input *in;
static Fl_Text_Buffer *buf;

static void done(void *) {
  char *t = buf->text();
  printf("input \"%s\" editor \"%s\"\n", in->value(), t);
  CHECK(!strcmp(in->value(), "ab"));
  CHECK(!strcmp(t, "xy"));   // typed into a program's editor subclass: an editor
  free(t);
  printf("ok\n");
  exit(0);
}

static void to_editor(void *ed) { Fl::focus((Fl_Widget *)ed); ((Fl_Widget *)ed)->redraw(); }

static uchar pixels[4 * 4 * 3];

int main(int argc, char **argv) {
  setenv("MOTIFQT_SCRIPT", "wait 700; key a; wait 50; key b; wait 500; key x; wait 50; key y", 0);
  memset(pixels, 200, sizeof pixels);
  Fl_RGB_Image icon(pixels, 4, 4, 3);
  Fl_Window win(300, 220);
  Fl_Menu_Bar bar(0, 0, 300, 25);
  bar.add("File/Open", 0, 0);
  ((Fl_Menu_Item *)bar.find_item("File/Open"))->image(&icon);
  MyGroup g(0, 25, 300, 60);
  MyScroll s(0, 25, 300, 60);
  in = new Fl_Input(40, 30, 200, 25, "In");
  s.end();
  g.end();
  buf = new Fl_Text_Buffer;
  MyEditor *ed = new MyEditor(10, 100, 280, 100);
  ed->buffer(buf);
  win.end();
  win.show(argc, argv);
  Fl::focus(in);
  Fl::add_timeout(1.0, to_editor, ed);
  Fl::add_timeout(2.0, done);
  return Fl::run();
}

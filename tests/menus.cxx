// FLTK's menus run as Qt's (qt/src/Fl_Menu.cxx): a menu bar, a choice, a
// menu button and a popup, answered by the test script ("popup <path>",
// motif-on-qt's docs/testing.md) and read back through FLTK's API.
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Menu_Button.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #e); exit(1); } } while (0)

static const char *last = "";
static void cb(Fl_Widget *, void *d) { last = (const char *)d; printf("callback %s\n", last); }

static Fl_Menu_Item bar_items[] = {
  {"&File", 0, 0, 0, FL_SUBMENU},
    {"&Open", FL_CTRL + 'o', cb, (void *)"open"},
    {"&Recent", 0, 0, 0, FL_SUBMENU},
      {"a.txt", 0, cb, (void *)"a.txt"},
      {0},
    {"&Quit", FL_CTRL + 'q', cb, (void *)"quit", FL_MENU_DIVIDER},
    {0},
  {"&Edit", 0, 0, 0, FL_SUBMENU},
    {"Undo", 0, cb, (void *)"undo", FL_MENU_INACTIVE},
    {"Wrap", 0, cb, (void *)"wrap", FL_MENU_TOGGLE},
    {"Left", 0, cb, (void *)"left", FL_MENU_RADIO | FL_MENU_VALUE},
    {"Right", 0, cb, (void *)"right", FL_MENU_RADIO},
    {0},
  {0}
};

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  Fl_Window win(300, 200, "menus");
  Fl_Menu_Bar bar(0, 0, 300, 25);
  bar.menu(bar_items);
  Fl_Choice choice(60, 60, 120, 25, "Size");
  choice.add("Small|Medium|Large");
  choice.value(1);
  Fl_Menu_Button button(60, 100, 120, 25, "Actions");
  button.add("Copy|Paste");
  win.end();
  win.show(argc, argv);
  Fl::flush();

  // the menu bar, as a click on its titles opens it
  const Fl_Menu_Item *v = bar.menu()->pulldown(bar.x(), bar.y(), bar.w(), bar.h(), bar.menu(), &bar, 0, 1);
  bar.picked(v);
  CHECK(!strcmp(last, "a.txt"));                      // popup Recent/a.txt
  v = bar.menu()->pulldown(bar.x(), bar.y(), bar.w(), bar.h(), bar.menu(), &bar, 0, 1);
  bar.picked(v);
  CHECK(!strcmp(last, "wrap"));                       // key Right, popup wrap
  CHECK(bar.find_item("&Edit/Wrap")->value());        // FLTK toggled it
  v = bar.menu()->pulldown(bar.x(), bar.y(), bar.w(), bar.h(), bar.menu(), &bar, 0, 1);
  bar.picked(v);
  CHECK(!strcmp(last, "right") && bar.find_item("&Edit/Right")->value() && !bar.find_item("&Edit/Left")->value());

  // a choice: its value
  v = choice.menu()->pulldown(choice.x(), choice.y(), choice.w(), choice.h(), choice.mvalue(), &choice);
  choice.picked(v);
  CHECK(choice.value() == 2);                         // popup Large
  // a menu button below itself, then a popup; closing gives NULL
  v = button.menu()->pulldown(button.x(), button.y(), button.w(), button.h(), 0, &button);
  CHECK(v && !strcmp(v->label(), "Paste"));
  v = button.menu()->popup(10, 10, "Title");
  CHECK(v == NULL);
  printf("ok\n");
  return 0;
}

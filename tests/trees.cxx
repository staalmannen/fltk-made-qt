// Fl_Tree as a Qt tree view (qt/src/Fl_Tree.cxx): a click on a row goes
// through FLTK's own Fl_Tree::handle (single mode selects only that item,
// Ctrl toggles and Shift extends in multi mode, the callback gets its
// reasons), an arrow opens a closed item through FLTK (its children then
// show), closed items' children have no rows, and an item's picture shows.
// Rows are clicked by number (the script's "click <tree> row", "arrow").
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Tree.H>
#include <FL/Fl_Pixmap.H>
#include <stdio.h>
#include <stdlib.h>

static Fl_Tree *single, *multi;
static int opened, selected_cb;

static const char *dot_xpm[] = {
  "8 8 2 1", "  c None", "x c #c02020",
  "  xxxx  ", " xxxxxx ", "xxxxxxxx", "xxxxxxxx", "xxxxxxxx", "xxxxxxxx", " xxxxxx ", "  xxxx  " };

static void cb(Fl_Widget *w, void *) {
  Fl_Tree *t = (Fl_Tree *)w;
  if (t->callback_reason() == FL_TREE_REASON_OPENED) opened++;
  if (t->callback_reason() == FL_TREE_REASON_SELECTED) selected_cb++;
}

static void check(void *) {
  Fl_Tree_Item *carrot = single->find_item("Veg/Carrot"), *apple = single->find_item("Fruit/Apple");
  int ms = 0;
  for (Fl_Tree_Item *i = multi->first_selected_item(); i; i = multi->next_selected_item(i)) ms |= 1 << (i->label()[0] - 'a');
  int ok = carrot && carrot->is_selected() && apple && !apple->is_selected() && single->find_item("Veg")->is_open()
           && opened == 1 && selected_cb >= 2 && ms == (1 | 4 | 8 | 16);
  printf("carrot %d apple %d veg open %d opened %d selected callbacks %d multi %#x\n", carrot && carrot->is_selected(),
         apple && apple->is_selected(), single->find_item("Veg")->is_open(), opened, selected_cb, ms);
  printf(ok ? "ok\n" : "FAILED\n");
  fflush(stdout);
  exit(!ok);
}

int main(int argc, char **argv) {
  // single rows: 0 Fruit, 1 Apple, 2 Banana, 3 Veg (closed; then 4 Carrot)
  setenv("MOTIFQT_SCRIPT", "wait 800; click Single row 1; wait 200; click Single row 3 arrow; wait 300;"
         " click Single row 4; wait 200; click Multi row 0; wait 150; click Multi row 2 ctrl; wait 150;"
         " click Multi row 4 shift; wait 400; shot trees.png", 0);
  Fl_Window win(440, 220, "trees");
  single = new Fl_Tree(10, 10, 200, 180, "Single");
  single->showroot(0);
  single->selectmode(FL_TREE_SELECT_SINGLE);
  single->callback(cb);
  single->add("Fruit/Apple");
  single->add("Fruit/Banana");
  single->add("Veg/Carrot");
  single->close("Veg", 0);
  single->find_item("Fruit/Apple")->usericon(new Fl_Pixmap(dot_xpm));
  multi = new Fl_Tree(220, 10, 200, 180, "Multi");
  multi->showroot(0);
  multi->selectmode(FL_TREE_SELECT_MULTI);
  const char *names[] = { "a", "b", "c", "d", "e" };
  for (int i = 0; i < 5; i++) multi->add(names[i]);
  win.end();
  win.show(argc, argv);
  Fl::add_timeout(3.5, check);
  return Fl::run();
}

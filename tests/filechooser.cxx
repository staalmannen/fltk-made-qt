//
// FLTK's file choosers run as Qt's file dialog (qt/src/): the program asks
// through FLTK's API (Fl_Native_File_Chooser, fl_file_chooser,
// fl_dir_chooser), the test script answers in the Qt dialog ("file <path>",
// motif-on-qt's docs/testing.md), and the program reads the answer through
// FLTK's API. argv[1] is a directory holding a.txt, b.txt and sub/.
//
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/filename.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unistd.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)

int main(int argc, char **argv) {
  if (argc < 2) return 2;
  setvbuf(stdout, NULL, _IONBF, 0);
  std::string dir = argv[1];
  Fl_Window win(200, 100, "filechooser");
  win.show();
  Fl::flush();

  // 1: open one file; FLTK's brace patterns
  {
    Fl_Native_File_Chooser c;
    c.type(Fl_Native_File_Chooser::BROWSE_FILE);
    c.title("Open");
    c.filter("Text\t*.{txt,text}\nAll Files\t*");
    c.directory(dir.c_str());
    CHECK(c.show() == 0);
    printf("open: %s\n", c.filename());
    CHECK(dir + "/a.txt" == c.filename());
    CHECK(c.count() == 1);
  }
  // 2: several
  {
    Fl_Native_File_Chooser c(Fl_Native_File_Chooser::BROWSE_MULTI_FILE);
    c.directory(dir.c_str());
    CHECK(c.show() == 0);
    CHECK(c.count() == 2);
    printf("multi: %s %s\n", c.filename(0), c.filename(1));
  }
  // 3: save, the filter's extension added; the filter chosen at start kept
  {
    Fl_Native_File_Chooser c(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);
    c.options(Fl_Native_File_Chooser::USE_FILTER_EXT);
    c.filter("Data\t*.dat\nText\t*.txt");
    c.filter_value(1);
    c.directory(dir.c_str());
    c.preset_file("untitled.txt");
    CHECK(c.show() == 0);
    printf("save: %s (filter %d)\n", c.filename(), c.filter_value());
    CHECK(dir + "/notes.txt" == c.filename());
    CHECK(c.filter_value() == 1);
  }
  // 4: a directory
  {
    Fl_Native_File_Chooser c(Fl_Native_File_Chooser::BROWSE_DIRECTORY);
    c.directory(dir.c_str());
    CHECK(c.show() == 0);
    printf("directory: %s\n", c.filename());
    CHECK(dir + "/sub" == c.filename());
  }
  // 5: cancelled
  {
    Fl_Native_File_Chooser c;
    c.directory(dir.c_str());
    CHECK(c.show() == 1);
  }
  // 6: fl_file_chooser, absolute and relative
  std::string start = dir + "/b.txt";
  fl_file_chooser_ok_label("Use File");
  char *f = fl_file_chooser("Pick", "Text Files (*.{txt,text})\tAll Files (*)", start.c_str(), 0);
  fl_file_chooser_ok_label(NULL);
  CHECK(f);
  printf("fl_file_chooser: %s\n", f);
  CHECK(dir + "/b.txt" == f);
  CHECK(chdir(dir.c_str()) == 0);
  f = fl_file_chooser("Pick", NULL, NULL, 1);    // starts at the last one
  CHECK(f);
  printf("relative: %s\n", f);
  CHECK(!strcmp(f, "a.txt"));
  // 7: fl_dir_chooser
  f = fl_dir_chooser("Folder", dir.c_str(), 0);
  CHECK(f);
  printf("fl_dir_chooser: %s\n", f);
  CHECK(dir + "/sub" == f);
  printf("ok\n");
  return 0;
}

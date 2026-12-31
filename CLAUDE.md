# FLTK made Qt (fltk-made-qt)

The genuine FLTK 1.3 (`fltk/`, unmodified) built on motif-on-qt's Xlib, so
FLTK programs run on Qt 6 without X11. FLTK draws its own widgets with core
Xlib, so this repository holds the build, tests and comparison; the Xlib
itself lives in motif-on-qt.

## Commands

```bash
cmake -B build && cmake --build build -j8 && ctest --test-dir build
```

motif-on-qt must be installed first (`MOTIF_ON_QT_PREFIX`, default
/usr/local). Headless runs: `QT_QPA_PLATFORM=offscreen MOTIFQT_SCRIPT="wait
1000; shot x.png; quit" build/fltk-src/test/tree`. Side by side with the
real X11 build: `tools/compare.sh test/tree` (Xvfb, ImageMagick).

## Layout

- `fltk/` FLTK 1.3.11 as released; never edit it
- `CMakeLists.txt` copies `fltk/` to `build/fltk-src` (FLTK builds in its
  tree), runs FLTK's configure (static, X extensions and OpenGL off,
  the system jpeg/png/zlib, else the bundled ones) and make; `cmake --install` runs make install
- `cmake/copy-autotools-tree.cmake` the copy, with generated files' times
  put in order (git does not keep them; make would rerun autoconf)
- `qt/` our replacements of single FLTK source files, laid over the copy
  before every build (`cmake/overlay.cmake`): Qt's file, message, input and colour dialogs for
  FLTK's choosers and fl_ask.cxx's common dialogs; Fl_Menu.cxx runs
  every menu (pulldown) as a Qt menu; Fl_Tooltip.cxx shows Qt tooltips;
  Fl_get_system_colors.cxx draws the default scheme's boxes with Qt's style,
  Fl_Light_Button.cxx its check/radio indicators, Fl_Scrollbar.cxx its scroll bars,
  Fl_Slider.cxx sliders, Fl_Choice.cxx Fl_Choice as a combo box, Fl_Tabs.cxx
  and Fl_Progress.cxx tabs and progress bars, Fl_Menu_Bar.cxx the menu bar
  (with Fl_Menu.cxx's fmq_menubar_open), Fl_Menu_Button/Fl_Counter.cxx
  their arrows, Fl_Widget.cxx the focus frame, Fl_Dial.cxx dials,
  Fl_Tree_Item/Fl_Tree_Prefs.cxx tree expanders, Fl_Group.cxx Fl_Spinner's
  arrows (label type 15), Fl_Check_Browser.cxx its check boxes,
  Fl_Return_Button.cxx a Qt default button, Fl_Input.cxx text
  fields as Qt line edits (multi-line: plain text edits) (mq_widgets.h; Fl_Input_.cxx's destructor drops
  them), Fl_Text_Display.cxx unstyled text displays and editors as Qt plain
  text edits (the buffer stays the model; Fl_Text_Editor.cxx passes keys and
  focus to Qt), Fl_Browser_.cxx plain Fl_Browser kinds as Qt list views
  (clicks replayed through handle() with find_item() answering the row;
  Fl_Group.cxx's destructor drops them), Fl_Tree.cxx plain trees as Qt
  tree views (the same replay, with fmq_forced_item). Each system handler answers only its own fields' messages. Start each
  from the upstream file and mark our changes; `qt/src/fmq_qt_dialogs.h`
  is ours (make does not track it: delete the .o files after changing it)
- `tests/filechooser.cxx`, `tests/dialogs.cxx`, `tests/menus.cxx`,
  `tests/tooltips.cxx`, `tests/look.cxx`, `tests/inputs.cxx`, `tests/textedit.cxx`, `tests/browsers.cxx`, `tests/trees.cxx`, `tests/nortti.cxx` (built with -fno-rtti, as dillo) FLTK's
  dialog, menu, tooltip, look and text field API on Qt's
- `tests/drawing.cxx` our check through FLTK's API; smoke tests run fluid
  and FLTK's test programs headless
- `tools/compare.sh` real X11 build vs ours

## Conventions

- Fix gaps in motif-on-qt's Xlib (`src/xlib.cpp`, `src/xt_events.cpp`,
  `src/xconn.cpp`), with a check in its `tests/xlib.c`; never patch
  `fltk/` (replace a whole file in `qt/` to put Qt underneath FLTK)
- After a motif-on-qt change: install it, delete the binaries in
  `build/fltk-src/test` and `fluid` (make does not track the installed
  library) and rebuild
- Verify against real FLTK: `tools/compare.sh`, screenshots side by side
- Commits end with the session attribution trailers; no model names in
  commits; push to `main`

## More

- docs/lessons.md - pitfalls found the hard way
- motif-on-qt's docs/testing.md - `MOTIFQT_SCRIPT` commands

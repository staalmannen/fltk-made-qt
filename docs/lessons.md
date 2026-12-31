# Lessons

## Building

- Static only (FLTK's default). A shared libfltk would link its own copy
  of the static motif-on-qt, the program a second one.
- Configure without every X extension (Xft, Xinerama, Xdbe, XFixes,
  XCursor, XRender) and without OpenGL: those are the real client
  libraries, which would talk to an X server with motif-on-qt's Display.
- FLTK 1.3 `dlopen`s libXrandr whenever dlopen exists, whatever configure
  said, and calls it with our Display: a crash. motif-on-qt's `dlopen`
  refuses X client libraries to the program.
- FLTK builds in its source tree, and its Makefile reruns autoconf when
  configure.ac looks newer than configure (as in a git checkout). The build
  copies the tree and sets the generated files' times in order.
- make does not know about the installed motif-on-qt: after changing it,
  delete the FLTK binaries so they are linked again. Deleting fluid too
  makes a parallel make regenerate the test programs' `*_ui.h` while fluid
  is being linked; build a second time if one fails to compile.

## Xlib gaps FLTK found (fixed in motif-on-qt)

- `XTextExtents16`, `XQueryTextExtents`, `XDrawImageString16`,
  `XDrawText16`, `XQLength`, `XGetSubImage`.
- `XListFonts` must list real XLFD names with sizes; FLTK picks a size from
  the list and got the smallest from an echoed pattern.
- FLTK walks Xlib's private region struct (`numRects`, `rects`) to draw
  masked pixmaps rectangle by rectangle (Fl_Tree's expanders).
- A new GC fills arcs as pie slices, not chords (rounded plastic boxes).
- `fl_draw_image` fills in an `XImage` itself, without `XInitImage`.
- FLTK's built-in pixmaps are static objects that free X resources at
  exit, after function-local static tables would have been destroyed.
- Enter events must carry the pointer's root position: FLTK puts its
  tooltips there.

## Comparing with real FLTK

- Xvfb has only 75 dpi bitmap fonts; ours are Qt's scalable fonts at the
  same pixel size, a little heavier and sometimes a pixel taller.
- Offscreen, a window counts as active, so a widget may show its keyboard
  focus box where the Xvfb run (no window manager) shows none.
- A Qt widget over an FLTK widget (text fields) gets the keys while it has
  Qt's focus; FLTK must not see a FocusOut for that (motif-on-qt keeps the
  X window focused), and FLTK's focus changes must move Qt's focus back
  (FL_FOCUS/FL_UNFOCUS). Scrolling and hiding parents move a widget
  without drawing it: an Fl::add_check places the Qt fields every loop.
- Scripted keys sent back to back are all handled by Qt before FLTK reads
  the first: put a short wait after a Tab, or the next key lands in the
  field Tab is leaving.

- Two overlays (Fl_Input.cxx, Fl_Text_Display.cxx) read mq_widgets.h's
  ClientMessages through `Fl::add_system_handler`: each must return 0 for
  ids it does not know, or the other never sees its fields' messages.
- An Fl_Text_Display's buffer can be shared or swapped: keep our modify
  callback on the buffer it was added to, and take it off in `buffer()`
  before the old buffer can go away.

- Programs are built with -fno-rtti (dillo): never dynamic_cast or typeid
  a widget or image a program may have made, even inside our overlays.
  Fl_Scroll is known by its scroll bar members, Fl_Text_Editor by its
  constructor registering it, RGB images and pixmaps by count() and d().
  tests/nortti.cxx is built that way. An exact class (Fl_Browser, not a
  subclass that draws its own items) is told by comparing the object's
  vtable pointer with that of an instance made once.
- Fl_Browser::displayed(line) means scrolled into view; visible(line) is
  the one hidden lines answer 0 to. Fl_Browser_::handle() selects nothing
  until update_top() has run (draw() runs it).
- Our registries of widgets must outlive static destructors (a program's
  static window is destroyed after them): allocate them, never destroy.
- Fl_Tree::next_visible_item is protected in the default ABI: walk the
  items with next() and check that every parent is open.
- An Fl_Pixmap reports d() == 1 here; tell it from an Fl_RGB_Image by
  count() > 1 (its XPM lines).

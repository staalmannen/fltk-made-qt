# fltk-made-qt

The genuine [FLTK](https://www.fltk.org) 1.3, unmodified, built on
[motif-on-qt](https://github.com/staalmannen/motif-on-qt)'s Xlib, so FLTK
programs compile as usual and run on Qt 6, without X11: on Wayland, on any
platform Qt runs on, or headless.

FLTK draws every widget itself with plain Xlib calls, so it looks exactly
as it does on X11: the same toolkit, just without the X server. The sister
projects take the other route for toolkits that hand widgets to the
system: [gtk-made-qt](https://github.com/staalmannen/gtk-made-qt) for GTK
and motif-on-qt for Motif and Athena;
[fox-made-qt](https://github.com/staalmannen/fox-made-qt) does for FOX what
this does for FLTK.

## What is here

- `fltk/` FLTK 1.3.11 exactly as released (Debian's
  `fltk1.3_1.3.11.orig.tar.gz`, sha256 `92805abc…cdcb2811ac`): the libraries,
  fluid (the interface designer), the test and demo programs, documentation
- `CMakeLists.txt` builds it against an installed motif-on-qt with FLTK's
  own configure and make, and runs the tests
- `tests/` our checks; `tools/compare.sh` puts a program built here next to
  the same program built against the real X11

Gaps found in Xlib are fixed in motif-on-qt, never in `fltk/`.

## Qt's dialogs

FLTK draws its widgets itself, so programs keep FLTK's look. Pieces of it
can be swapped for Qt's, one source file at a time (`qt/`, laid over the
copy at build time), without touching `fltk/` or the programs:

- **File choosers**: `Fl_Native_File_Chooser`, `fl_file_chooser()` and
  `fl_dir_chooser()` run Qt's file dialog (through motif-on-qt's
  `mq_file_dialog`). FLTK already hands its native chooser to GTK's dialog
  when it finds GTK at run time; `qt/src/Fl_Native_File_Chooser_GTK.cxx`
  is that hand-off with Qt's dialog in GTK's place, and
  `qt/src/fl_file_dir.cxx` adds the same in front of FLTK's own chooser.
  Filters (`*.{cxx,h}` braces included), the chosen filter, presets,
  `SAVEAS_CONFIRM`, `USE_FILTER_EXT` and fluid's "Use Image" button text
  carry over. fluid's Open, Save As and image choosers use it.
  Programs that create an `Fl_File_Chooser` themselves keep FLTK's.
- **Common dialogs**: `fl_message`, `fl_alert`, `fl_ask`, `fl_choice`
  (and `fl_choice_n`, Escape told apart), `fl_input` and `fl_password` run
  as Qt's message box and input dialog (`qt/src/fl_ask.cxx`), with FLTK's
  buttons in FLTK's order, its default button and `fl_message_title`.
- **Colour**: `fl_color_chooser()` runs Qt's colour dialog
  (`qt/src/Fl_Color_Chooser.cxx`); the `Fl_Color_Chooser` widget stays
  FLTK's.

- **Menus**: menu bars, `Fl_Choice`, `Fl_Menu_Button` and popups run as
  Qt menus (`qt/src/Fl_Menu.cxx`, at `Fl_Menu_Item::pulldown`, which every
  FLTK menu goes through): FLTK's labels with their `&` mnemonics, shortcut
  text, check and radio items, dividers, inactive items and submenus.
  Moving across the menu bar, or Left and Right, opens the next title's
  menu. The choice is handed back to FLTK, which runs the callbacks and
  toggles items as before. Item images (`Fl_Menu_Item::image`, multi
  labels with an image) show as icons; custom label types show as plain
  text. FLTK's own menu windows are left out.
- **Tooltips**: shown as Qt's tooltips (`qt/src/Fl_Tooltip.cxx`), with
  FLTK's own timing (`Fl_Tooltip::delay` and friends) deciding when.

- **Look**: the default scheme draws FLTK's boxes and frames with Qt's
  style and takes FLTK's colours (background, text, field and selection)
  from Qt's palette (`qt/src/Fl_get_system_colors.cxx`, with motif-on-qt's
  `mq_style.h`). Up boxes become push buttons, or panels with a raised
  frame when large; down boxes become text fields on the field colour,
  check boxes when small and square, pressed buttons otherwise; round
  down boxes radio indicators. Check and round buttons draw Qt's check
  box and radio indicators, checked or not (`qt/src/Fl_Light_Button.cxx`),
  and scroll bars are Qt's, with the thumb where FLTK has it
  (`qt/src/Fl_Scrollbar.cxx`). Plain and "nice" sliders (also in
  Fl_Value_Slider) are Qt's, the handle where FLTK has it
  (`qt/src/Fl_Slider.cxx`); fill sliders stay FLTK's. Fl_Choice is Qt's
  combo box (`qt/src/Fl_Choice.cxx`). Tabs and their pane are Qt's, with
  FLTK's labels (`qt/src/Fl_Tabs.cxx`), progress bars too
  (`qt/src/Fl_Progress.cxx`), and engraved and embossed frames become
  Qt's group box frame. The menu bar is Qt's, with the title whose menu
  is open highlighted (`qt/src/Fl_Menu_Bar.cxx`); menu buttons and
  counters show Qt's arrows (`qt/src/Fl_Menu_Button.cxx`,
  `qt/src/Fl_Counter.cxx`), and the keyboard focus is Qt's focus frame,
  not a dotted box (`qt/src/Fl_Widget.cxx`). Dials are Qt dials, the
  fill dial excepted (`qt/src/Fl_Dial.cxx`), and Fl_Tree's default +/-
  icons are Qt's branch arrows (`qt/src/Fl_Tree_Item.cxx`,
  `Fl_Tree_Prefs.cxx`; icons a program sets stay). Fl_Spinner's buttons show Qt's
  arrows (its constructor is in `qt/src/Fl_Group.cxx`, which gives them a
  label type of ours in FLTK's last slot, 15), and Fl_Check_Browser's
  items have Qt check boxes (`qt/src/Fl_Check_Browser.cxx`).
  Fl_Return_Button is Qt's default button, without the return arrow
  (`qt/src/Fl_Return_Button.cxx`), and Fl_Tree's current item has Qt's
  focus frame. Colours a program sets on a widget are kept.
- **List boxes**: Fl_Browser, Fl_Hold_Browser, Fl_Select_Browser and
  Fl_Multi_Browser are Qt list views (`qt/src/Fl_Browser_.cxx`, with
  motif-on-qt's `mq_widgets.h`). FLTK keeps the lines, their selection and
  the top line; the list shows them as Fl_Browser formats them (the `@`
  codes: bold, italic, fixed, sizes, colours, centred, right, underlined,
  separators, inactive lines; hidden lines left out) with Qt's scroll bars.
  A click is replayed through FLTK's own event handling, so `when()`,
  Shift and Ctrl selection, drags, double clicks (`Fl::event_clicks()`)
  and callbacks are FLTK's. Browsers that draw differently stay FLTK's:
  subclasses (Fl_File_Browser, programs' own), columns and icons.
- **Trees**: a plain Fl_Tree is a Qt tree view (`qt/src/Fl_Tree.cxx`,
  with `mq_widgets.h`'s MqTree). FLTK keeps the items, which are open and
  which selected; the view shows the open items' children, bold and italic
  labels, inactive items and the items' pictures (RGB images and pixmaps).
  A click is replayed through Fl_Tree's own event handling with the item it
  was on, so the select modes, Shift and Ctrl, `when()` and the callback
  reasons are FLTK's, and the arrows open and close items through FLTK.
  Trees holding widgets, reordering by dragging (single draggable mode),
  subclasses and other schemes stay FLTK's.
- **Text fields**: single-line inputs (Fl_Input, Fl_Int_Input,
  Fl_Float_Input, Fl_Secret_Input, Fl_Output, and those inside
  Fl_Value_Input, Fl_Spinner and Fl_Input_Choice) are real Qt line edits
  laid over the widget (`qt/src/Fl_Input.cxx`, with motif-on-qt's
  `mq_widgets.h`): Qt's editing, selection, clipboard, undo, context menu
  and input methods. FLTK keeps the widget: what is typed sets its value
  and runs its callback as FLTK's own editing does (`when()` honoured),
  values and cursor positions the program sets show, Tab, Return and
  shortcuts reach FLTK, and FLTK's focus, deactivation, hiding, tabs and
  scrolling move the Qt field along. Int and float inputs refuse what
  cannot make a number. Multiline inputs and outputs are Qt plain text
  edits the same way (wrapping with `FL_INPUT_WRAP`, Tab typing a tab
  when the program turns `tab_nav` off). A scheme the program or `FLTK_SCHEME` picks (plastic, gtk+,
  gleam) stays FLTK's.
- **Text editors**: Fl_Text_Editor and Fl_Text_Display without syntax
  colours are Qt plain text edits (`qt/src/Fl_Text_Display.cxx`). FLTK
  keeps its Fl_Text_Buffer, cursor and selection: what is typed becomes
  buffer inserts and removes (modify callbacks run, the callback runs as
  for FLTK's typing), Qt's cursor and selection become FLTK's, and the
  program's buffer changes show. Displays are read-only; keys Qt leaves
  alone (Ctrl+S ...) reach FLTK's shortcuts. Styled text
  (`highlight_data`, as in the editor demo and fluid's code editor) and
  line numbers stay FLTK's.

FLTK's own common dialogs, file and colour choosers, menu windows and
tooltip window are no longer built; the classes a program uses directly
(Fl_File_Chooser, Fl_Color_Chooser ...) stay FLTK's.

## Building

motif-on-qt has to be installed first (by default in `/usr/local`; it puts
its Xlib in `lib/motif-on-qt`, away from the system's). Then:

```bash
cmake -B build && cmake --build build -j8 && ctest --test-dir build
```

```bash
sudo cmake --install build
```

`-DMOTIF_ON_QT_PREFIX=/opt/mq` points at another motif-on-qt install,
`-DCMAKE_INSTALL_PREFIX` sets where FLTK goes. FLTK's own copies of libjpeg,
libpng and zlib are used, so nothing else is needed.

It installs, without touching a system FLTK:

- `lib/fltk-made-qt/libfltk.a`, `libfltk_images.a`, `libfltk_forms.a`;
  libjpeg, libpng and zlib are the system's, as in distributions' FLTK
  (without them, or with `-DFMQ_BUNDLED_IMAGE_LIBS=ON`, FLTK's bundled
  `libfltk_jpeg.a`, `libfltk_png.a`, `libfltk_z.a` are built and installed)
- `lib/fltk-made-qt/bin/`: `fltk-config`, `fluid`
- `bin/fltk-made-qt-env`
- `include/fltk-made-qt/FL/`, `share/fltk-made-qt/` (manual pages, docs)

## Building FLTK programs

Use FLTK's own `fltk-config` from that directory, as with any FLTK:

```bash
CONFIG=/usr/local/lib/fltk-made-qt/bin/fltk-config
```

```bash
g++ $($CONFIG --cxxflags) hello.cxx -o hello $($CONFIG --ldstaticflags --use-images)
```

The libraries are static only (motif-on-qt is a static library too), so
programs need nothing of FLTK or X11 at run time: only Qt.

For a program with its own build (configure, CMake, make),
`fltk-made-qt-env` (installed in `bin/`) puts this `fltk-config` first on
PATH and the FLTK and motif-on-qt directories in CPPFLAGS and LDFLAGS:

```bash
eval "$(fltk-made-qt-env)"; ./configure
```

## Running headless

```bash
QT_QPA_PLATFORM=offscreen MOTIFQT_SCRIPT="wait 1000; shot fluid.png; quit" fluid
```

`MOTIFQT_SCRIPT` is motif-on-qt's test script (see its docs/testing.md).

## Not included

- Xft (anti-aliased fonts through the X server), Xinerama, Xdbe, XFixes,
  XCursor, XRender and OpenGL: they are X extensions, and FLTK is built
  without them. Text uses core-font names, which motif-on-qt draws with
  Qt's fonts.
- FLTK 1.4 (its X11 backend needs the same treatment; not done yet).

## Licence

FLTK is LGPL 2 with exceptions that allow static linking (`fltk/COPYING`).
Our files are LGPL 2.1 or later (`LICENSE.LGPL`).

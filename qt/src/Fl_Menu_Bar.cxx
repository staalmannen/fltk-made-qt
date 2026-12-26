//
// "$Id$"
//
// Menu bar widget for the Fast Light Tool Kit (FLTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     http://www.fltk.org/COPYING.php
//
// Please report all bugs and problems on the following page:
//
//     http://www.fltk.org/str.php
//

#include <FL/Fl.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/fl_draw.H>

// fltk-made-qt: the default scheme's menu bar drawn with Qt's style (its
// background and the title whose Qt menu is open, qt/src/Fl_Menu.cxx)
#include <FL/fl_draw.H>
#include <FL/x.H>
#include <mq_style.h>
extern const Fl_Menu_Item *fmq_menubar_open;

void Fl_Menu_Bar::draw() {
  // fltk-made-qt: Qt's bar unless the program chose a box or a scheme
  int qt = !Fl::scheme() && mq_use_qt_style() && fl_gc && fl_window && box() == FL_UP_BOX;
  if (qt) {
    fl_color(color());
    fl_rectf(x(), y(), w(), h());
    mq_style_draw(fl_display, fl_window, fl_gc, MQ_STYLE_MENU_BAR, active_r() ? 0 : MQ_STYLE_DISABLED,
                  x(), y(), w(), h(), -1);
  } else
  draw_box();
  if (!menu() || !menu()->text) return;
  const Fl_Menu_Item* m;
  int X = x()+6;
  for (m=menu()->first(); m->text; m = m->next()) {
    int W = m->measure(0,this) + 16;
    if (qt && m == fmq_menubar_open) {   // fltk-made-qt: the open title, in Qt's colours
      mq_style_draw(fl_display, fl_window, fl_gc, MQ_STYLE_MENU_BAR_ITEM, MQ_STYLE_ON,
                    X - 6, y() + 1, W, h() - 2, -1);
      unsigned rgb = mq_style_palette(MQ_PALETTE_HIGHLIGHTED_TEXT);
      Fl_Color tc = textcolor();
      textcolor(fl_rgb_color((uchar)(rgb >> 16), (uchar)(rgb >> 8), (uchar)rgb));
      m->draw(X, y(), W, h(), this);
      textcolor(tc);
    } else
    m->draw(X, y(), W, h(), this);
    X += W;
    if (m->flags & FL_MENU_DIVIDER) {
      int y1 = y() + Fl::box_dy(box());
      int y2 = y1 + h() - Fl::box_dh(box()) - 1;

      // Draw a vertical divider between menus...
      fl_color(FL_DARK3);
      fl_yxline(X - 6, y1, y2);
      fl_color(FL_LIGHT3);
      fl_yxline(X - 5, y1, y2);
    }
  }
}

int Fl_Menu_Bar::handle(int event) {
  const Fl_Menu_Item* v;
  if (menu() && menu()->text) switch (event) {
  case FL_ENTER:
  case FL_LEAVE:
    return 1;
  case FL_PUSH:
    v = 0;
  J1:
    v = menu()->pulldown(x(), y(), w(), h(), v, this, 0, 1);
    picked(v);
    return 1;
  case FL_SHORTCUT:
    if (visible_r()) {
      v = menu()->find_shortcut(0, true);
      if (v && v->submenu()) goto J1;
    }
    return test_shortcut() != 0;
  }
  return 0;
}


Fl_Menu_Bar::Fl_Menu_Bar(int X, int Y, int W, int H,const char *l)
: Fl_Menu_(X,Y,W,H,l) 
{
}

//
// End of "$Id$".
//

//
// "$Id$"
//
// Menu code for the Fast Light Tool Kit (FLTK).
//
// Copyright 1998-2015 by Bill Spitzak and others.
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

// Warning: this menu code is quite a mess!

// This file contains code for implementing Fl_Menu_Item, and for
// methods for bringing up popup menu hierarchies without using the
// Fl_Menu_ widget.

#include <FL/Fl.H>
#include <FL/Fl_Menu_Window.H>
#include <FL/x.H>
// fltk-made-qt: menus run as Qt's (motif-on-qt's include/mq_menus.h)
#include <mq_menus.h>
#include <FL/Fl_Multi_Label.H>
#include <FL/Fl_Pixmap.H>
#include <FL/Fl_Image.H>
#include <vector>
#include <string>
#include <FL/Fl_Menu_.H>
#include <FL/fl_draw.H>
#include <stdio.h>
#include "flstring.h"

/** Size of the menu starting from this menu item.

  This method counts all menu items starting with \p this menu item,
  including all menu items in the same (sub)menu level, all nested
  submenus, \b and the terminating empty (0) menu item.

  It does \b not count menu items referred to by FL_SUBMENU_POINTER
  menu items (except the single menu item with FL_SUBMENU_POINTER).

  All menu items counted are consecutive in memory (one array).

  Example:

  \code
    schemechoice = new Fl_Choice(X+125,Y,140,25,"FLTK Scheme");
    schemechoice->add("none");
    schemechoice->add("plastic");
    schemechoice->add("gtk+");
    schemechoice->add("gleam");
    printf("schemechoice->menu()->size() = %d\n", schemechoice->menu()->size());
  \endcode

  Output:

  schemechoice->menu()->%size() = 5
*/
int Fl_Menu_Item::size() const {
  const Fl_Menu_Item* m = this;
  int nest = 0;
  for (;;) {
    if (!m->text) {
      if (!nest) return (int) (m-this+1);
      nest--;
    } else if (m->flags & FL_SUBMENU) {
      nest++;
    }
    m++;
  }
}

// Advance a pointer to next visible or invisible item of a menu array, 
// skipping the contents of submenus.
static const Fl_Menu_Item* next_visible_or_not(const Fl_Menu_Item* m) {
  int nest = 0;
  do {
    if (!m->text) {
      if (!nest) return m;
      nest--;
    } else if (m->flags&FL_SUBMENU) {
      nest++;
    }
    m++;
  }
  while (nest);
  return m;
}

/**
  Advance a pointer by n items through a menu array, skipping
  the contents of submenus and invisible items.  There are two calls so
  that you can advance through const and non-const data.
*/
const Fl_Menu_Item* Fl_Menu_Item::next(int n) const {
  if (n < 0) return 0; // this is so selected==-1 returns NULL
  const Fl_Menu_Item* m = this;
  if (!m->visible()) n++;
  while (n) {
    m = next_visible_or_not(m);
    if (m->visible() || !m->text) n--;
  }
  return m;
}

// appearance of current menus are pulled from this parent widget:
static const Fl_Menu_* button=0;

////////////////////////////////////////////////////////////////


#define LEADING 4 // extra vertical leading

extern char fl_draw_shortcut;

/** 
  Measures width of label, including effect of & characters. 
  Optionally, can get height if hp is not NULL. 
*/
int Fl_Menu_Item::measure(int* hp, const Fl_Menu_* m) const {
  Fl_Label l;
  l.value   = text;
  l.image   = 0;
  l.deimage = 0;
  l.type    = labeltype_;
  l.font    = labelsize_ || labelfont_ ? labelfont_ : (m ? m->textfont() : FL_HELVETICA);
  l.size    = labelsize_ ? labelsize_ : m ? m->textsize() : FL_NORMAL_SIZE;
  l.color   = FL_FOREGROUND_COLOR; // this makes no difference?
  fl_draw_shortcut = 1;
  int w = 0; int h = 0;
  l.measure(w, hp ? *hp : h);
  fl_draw_shortcut = 0;
  if (flags & (FL_MENU_TOGGLE|FL_MENU_RADIO)) w += FL_NORMAL_SIZE;
  return w;
}

/** Draws the menu item in bounding box x,y,w,h, optionally selects the item. */
void Fl_Menu_Item::draw(int x, int y, int w, int h, const Fl_Menu_* m,
			int selected) const {
  Fl_Label l;
  l.value   = text;
  l.image   = 0;
  l.deimage = 0;
  l.type    = labeltype_;
  l.font    = labelsize_ || labelfont_ ? labelfont_ : (m ? m->textfont() : FL_HELVETICA);
  l.size    = labelsize_ ? labelsize_ : m ? m->textsize() : FL_NORMAL_SIZE;
  l.color   = labelcolor_ ? labelcolor_ : m ? m->textcolor() : int(FL_FOREGROUND_COLOR);
  if (!active()) l.color = fl_inactive((Fl_Color)l.color);
  Fl_Color color = m ? m->color() : FL_GRAY;
  if (selected) {
    Fl_Color r = m ? m->selection_color() : FL_SELECTION_COLOR;
    Fl_Boxtype b = m && m->down_box() ? m->down_box() : FL_FLAT_BOX;
    if (fl_contrast(r,color)!=r) { // back compatibility boxtypes
      if (selected == 2) { // menu title
	r = color;
	b = m ? m->box() : FL_UP_BOX;
      } else {
	r = (Fl_Color)(FL_COLOR_CUBE-1); // white
	l.color = fl_contrast((Fl_Color)labelcolor_, r);
      }
    } else {
      l.color = fl_contrast((Fl_Color)labelcolor_, r);
    }
    if (selected == 2) { // menu title
      fl_draw_box(b, x, y, w, h, r);
      x += 3;
      w -= 8;
    } else {
      fl_draw_box(b, x+1, y-(LEADING-2)/2, w-2, h+(LEADING-2), r);
    }
  }

  if (flags & (FL_MENU_TOGGLE|FL_MENU_RADIO)) {
    int d = (h - FL_NORMAL_SIZE + 1) / 2;
    int W = h - 2 * d;

    if (flags & FL_MENU_RADIO) {
      fl_draw_box(FL_ROUND_DOWN_BOX, x+2, y+d, W, W, FL_BACKGROUND2_COLOR);
      if (value()) {
	int tW = (W - Fl::box_dw(FL_ROUND_DOWN_BOX)) / 2 + 1;
	if ((W - tW) & 1) tW++;	// Make sure difference is even to center
	int td = (W - tW) / 2;
        if (Fl::is_scheme("gtk+")) {
	  fl_color(FL_SELECTION_COLOR);
	  tW --;
	  fl_pie(x + td + 1, y + d + td - 1, tW + 3, tW + 3, 0.0, 360.0);
	  fl_color(fl_color_average(FL_WHITE, FL_SELECTION_COLOR, 0.2f));
	} else fl_color(labelcolor_);

	switch (tW) {
	  // Larger circles draw fine...
	  default :
            fl_pie(x + td + 2, y + d + td, tW, tW, 0.0, 360.0);
	    break;

          // Small circles don't draw well on many systems...
	  case 6 :
	    fl_rectf(x + td + 4, y + d + td, tW - 4, tW);
	    fl_rectf(x + td + 3, y + d + td + 1, tW - 2, tW - 2);
	    fl_rectf(x + td + 2, y + d + td + 2, tW, tW - 4);
	    break;

	  case 5 :
	  case 4 :
	  case 3 :
	    fl_rectf(x + td + 3, y + d + td, tW - 2, tW);
	    fl_rectf(x + td + 2, y + d + td + 1, tW, tW - 2);
	    break;

	  case 2 :
	  case 1 :
	    fl_rectf(x + td + 2, y + d + td, tW, tW);
	    break;
	}

	if (Fl::is_scheme("gtk+")) {
	  fl_color(fl_color_average(FL_WHITE, FL_SELECTION_COLOR, 0.5));
	  fl_arc(x + td + 2, y + d + td, tW + 1, tW + 1, 60.0, 180.0);
	}
      }
    } else {
      fl_draw_box(FL_DOWN_BOX, x+2, y+d, W, W, FL_BACKGROUND2_COLOR);
      if (value()) {
	if (Fl::is_scheme("gtk+")) {
	  fl_color(FL_SELECTION_COLOR);
	} else {
	  fl_color(labelcolor_);
	}
	int tx = x + 5;
	int tw = W - 6;
	int d1 = tw/3;
	int d2 = tw-d1;
	int ty = y + d + (W+d2)/2-d1-2;
	for (int n = 0; n < 3; n++, ty++) {
	  fl_line(tx, ty, tx+d1, ty+d1);
	  fl_line(tx+d1, ty+d1, tx+tw-1, ty+d1-d2+1);
	}
      }
    }
    x += W + 3;
    w -= W + 3;
  }

  if (!fl_draw_shortcut) fl_draw_shortcut = 1;
  l.draw(x+3, y, w>6 ? w-6 : 0, h, FL_ALIGN_LEFT);
  fl_draw_shortcut = 0;
}


/**
  Pulldown() is similar to popup(), but a rectangle is
  provided to position the menu.  The menu is made at least W
  wide, and the picked item is centered over the rectangle
  (like Fl_Choice uses).  If picked is zero or not
  found, the menu is aligned just below the rectangle (like a pulldown
  menu).
  <P>The title and menubar arguments are used
  internally by the Fl_Menu_Bar widget.
*/
// fltk-made-qt: an item's text and image: plain labels, image labels
// (Fl_Menu_Item::image) and multi-labels (image and text)
static void fmq_label_parts(const char *l, int type, std::string& text, Fl_Image*& img) {
  if (!l) return;
  if (type == _FL_IMAGE_LABEL) { if (!img) img = (Fl_Image*)l; }
  else if (type == _FL_MULTI_LABEL) {
    const Fl_Multi_Label *ml = (const Fl_Multi_Label*)l;
    fmq_label_parts(ml->labela, ml->typea, text, img);
    fmq_label_parts(ml->labelb, ml->typeb, text, img);
  } else text += l;
}

static void fmq_set_icon(MqMenu *qm, int id, Fl_Image *img) {
  if (!img || img->w() <= 0 || img->h() <= 0) return;
  // no dynamic_cast: programs built without RTTI (dillo) have images too.
  // An RGB image has one data block and a depth; a pixmap its XPM lines.
  Fl_RGB_Image *rgb = 0, *made = 0;
  if (img->count() == 1 && img->d() >= 1) rgb = (Fl_RGB_Image *)img;
  else if (img->count() > 1) rgb = made = new Fl_RGB_Image((Fl_Pixmap *)img);
  else return;
  int w = rgb->w(), h = rgb->h(), d = rgb->d(), ld = rgb->ld() ? rgb->ld() : w * d;
  const uchar *px = rgb->count() ? (const uchar*)rgb->data()[0] : 0;
  if (px && d >= 1) {
    std::vector<unsigned int> argb((size_t)w * h);
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) {
        const uchar *p = px + y * ld + x * d;
        unsigned r, g, b, a = 255;
        if (d >= 3) { r = p[0]; g = p[1]; b = p[2]; if (d == 4) a = p[3]; }
        else { r = g = b = p[0]; if (d == 2) a = p[1]; }
        argb[(size_t)y * w + x] = (a << 24) | (r << 16) | (g << 8) | b;
      }
    mq_menu_set_icon(qm, id, &argb[0], w, h);
  }
  delete made;
}

// fltk-made-qt: Qt's menus. Items get ids by their place in `items`.
static void fmq_add_items(MqMenu *qm, const Fl_Menu_Item *m, std::vector<const Fl_Menu_Item*>& items) {
  for (m = m ? m->first() : 0; m && m->text; m = m->next()) {
    int fl = 0;
    if (!m->active()) fl |= MQ_MENU_DISABLED;
    if (m->submenu()) {
      const Fl_Menu_Item *sub = (m->flags & FL_SUBMENU_POINTER) ? (const Fl_Menu_Item*)m->user_data() : m + 1;
      std::string text; Fl_Image *img = 0;
      fmq_label_parts(m->label(), m->labeltype_, text, img);
      fmq_add_items(mq_menu_add_submenu(qm, text.c_str(), fl), sub, items);
    } else {
      if (m->flags & FL_MENU_RADIO) fl |= MQ_MENU_RADIO;
      else if (m->flags & FL_MENU_TOGGLE) fl |= MQ_MENU_CHECK;
      if (m->value()) fl |= MQ_MENU_CHECKED;
      const char *sc = m->shortcut_ ? fl_shortcut_label(m->shortcut_) : 0;
      std::string text; Fl_Image *img = 0;
      fmq_label_parts(m->label(), m->labeltype_, text, img);
      mq_menu_add_item(qm, text.c_str(), sc && *sc ? sc : 0, fl, (int)items.size());
      fmq_set_icon(qm, (int)items.size(), img);
      items.push_back(m);
    }
    if (m->flags & FL_MENU_DIVIDER) mq_menu_add_separator(qm);
  }
}

static const Fl_Menu_Item *fmq_run(const Fl_Menu_Item *menu, int x, int y, int minw, const Fl_Menu_Item *at,
                                   const Fl_Menu_Item *title, const MqMenuZone *zones, int nz, int cur, int *result) {
  std::vector<const Fl_Menu_Item*> items;
  MqMenu *qm = mq_menu_new();
  if (title && title->text) mq_menu_add_title(qm, title->text);
  fmq_add_items(qm, menu, items);
  int at_id = -1;
  for (size_t i = 0; i < items.size(); i++) if (items[i] == at) at_id = (int)i;
  int r = mq_menu_popup(fl_display, qm, x, y, minw, at_id, zones, nz, cur);
  mq_menu_free(qm);
  *result = r;
  return r >= 0 && r < (int)items.size() ? items[r] : 0;
}

// fltk-made-qt: the menu bar title whose Qt menu is open (Fl_Menu_Bar.cxx
// draws it highlighted; FLTK does not repaint while the Qt menu runs, so
// the bar is drawn before)
const Fl_Menu_Item *fmq_menubar_open = 0;
static void fmq_show_open_title(const Fl_Menu_Item *t) {
  fmq_menubar_open = t;
  if (button) { ((Fl_Widget *)button)->redraw(); Fl::flush(); }
}

static const Fl_Menu_Item *fmq_qt_pulldown(const Fl_Menu_Item *menu, int X, int Y, int W, int H,
                                           const Fl_Menu_Item *initial, const Fl_Menu_Item *t, int menubar) {
  int r;
  if (!menubar) {
    // a choice puts its current item over itself; a menu button opens below
    if (initial) return fmq_run(menu, X, Y, W, initial, t, 0, 0, -1, &r);
    if (W || H) return fmq_run(menu, X, Y + H, W, 0, t, 0, 0, -1, &r);
    return fmq_run(menu, X, Y, 0, 0, t, 0, 0, -1, &r);
  }
  // a menu bar: its titles as FLTK lays them out (menuwindow::titlex)
  std::vector<const Fl_Menu_Item*> titles;
  std::vector<MqMenuZone> zones;
  int xx = 3, cur = -1;
  for (const Fl_Menu_Item *m = menu->first(); m && m->text; m = m->next()) {
    int w = m->measure(0, button) + 16;
    MqMenuZone z = { X + xx - 8, Y, w, H };
    zones.push_back(z);
    titles.push_back(m);
    if (m == initial) cur = (int)titles.size() - 1;
    xx += w;
  }
  if (titles.empty()) return 0;
  if (cur < 0) {
    int ex = Fl::event_x_root();
    for (size_t i = 0; i < zones.size(); i++)
      if (ex >= zones[i].x && ex < zones[i].x + zones[i].width) cur = (int)i;
    if (cur < 0) return 0;
  }
  for (;;) {
    const Fl_Menu_Item *tm = titles[cur];
    if (!tm->submenu()) return tm->active() ? tm : 0;   // a plain item on the bar
    const Fl_Menu_Item *sub = (tm->flags & FL_SUBMENU_POINTER) ? (const Fl_Menu_Item*)tm->user_data() : tm + 1;
    fmq_show_open_title(tm);
    const Fl_Menu_Item *m = fmq_run(sub, zones[cur].x, Y + H, 0, 0, 0, &zones[0], (int)zones.size(), cur, &r);
    if (m) return m;
    int n = (int)titles.size();
    if (MQ_MENU_IS_ZONE(r)) cur = MQ_MENU_ZONE_INDEX(r);
    else if (r == MQ_MENU_LEFT) cur = (cur + n - 1) % n;
    else if (r == MQ_MENU_RIGHT) cur = (cur + 1) % n;
    else return 0;
  }
}

const Fl_Menu_Item* Fl_Menu_Item::pulldown(
    int X, int Y, int W, int H,
    const Fl_Menu_Item* initial_item,
    const Fl_Menu_* pbutton,
    const Fl_Menu_Item* t,
    int menubar) const {
  Fl_Group::current(0); // fix possible user error...

  // track the Fl_Menu_ widget to make sure we notice if it gets
  // deleted while the menu is open (STR #3503)
  Fl_Widget_Tracker wp((Fl_Widget *)pbutton);

  button = pbutton;
  if (pbutton && pbutton->window()) {
    for (Fl_Window* w = pbutton->window(); w; w = w->window()) {
      X += w->x();
      Y += w->y();
    }
  } else {
    X += Fl::event_x_root()-Fl::event_x();
    Y += Fl::event_y_root()-Fl::event_y();
  }
  // fltk-made-qt: Qt's menu in place of FLTK's menu windows
  const Fl_Menu_Item *m = fmq_qt_pulldown(this, X, Y, W, H, initial_item, t, menubar);
  if (menubar && fmq_menubar_open) {
    fmq_menubar_open = 0;
    if (!(pbutton && wp.deleted()) && button) ((Fl_Widget *)button)->redraw();
  }
  if (pbutton && wp.deleted()) return NULL;
  return m;
}

/**
  This method is called by widgets that want to display menus.

  The menu stays up until the user picks an item or dismisses it.
  The selected item (or NULL if none) is returned. <I>This does not
  do the callbacks or change the state of check or radio items.</I>

  X,Y is the position of the mouse cursor, relative to the
  window that got the most recent event (usually you can pass 
  Fl::event_x() and Fl::event_y() unchanged here).

  \p title is a character string title for the menu.  If
  non-zero a small box appears above the menu with the title in it.

  The menu is positioned so the cursor is centered over the item 
  picked.  This will work even if \p picked is in a submenu.
  If \p picked is zero or not in the menu item table the menu is
  positioned with the cursor in the top-left corner.

  \p button is a pointer to an Fl_Menu_ from which the color and
  boxtypes for the menu are pulled.  If NULL then defaults are used.
*/
const Fl_Menu_Item* Fl_Menu_Item::popup(
  int X, int Y,
  const char* title,
  const Fl_Menu_Item* picked,
  const Fl_Menu_* button
  ) const {
  static Fl_Menu_Item dummy; // static so it is all zeros
  dummy.text = title;
  return pulldown(X, Y, 0, 0, picked, button, title ? &dummy : 0);
}

/**
  Search only the top level menu for a shortcut.  
  Either &x in the label or the shortcut fields are used.

  This tests the current event, which must be an FL_KEYBOARD or 
  FL_SHORTCUT, against a shortcut value.

  \param ip returns the index of the item, if \p ip is not NULL.
  \param require_alt if true: match only if Alt key is pressed.

  \return found Fl_Menu_Item or NULL
*/
const Fl_Menu_Item* Fl_Menu_Item::find_shortcut(int* ip, const bool require_alt) const {
  const Fl_Menu_Item* m = this;
  if (m) for (int ii = 0; m->text; m = next_visible_or_not(m), ii++) {
    if (m->active()) {
      if (Fl::test_shortcut(m->shortcut_)
	 || Fl_Widget::test_shortcut(m->text, require_alt)) {
	if (ip) *ip=ii;
	return m;
      }
    }
  }
  return 0;
}

// Recursive search of all submenus for anything with this key as a
// shortcut.  Only uses the shortcut field, ignores &x in the labels:
/**
  This is designed to be called by a widgets handle() method in
  response to a FL_SHORTCUT event.  If the current event matches
  one of the items shortcut, that item is returned.  If the keystroke
  does not match any shortcuts then NULL is returned.  This only
  matches the shortcut() fields, not the letters in the title
  preceeded by '
*/
const Fl_Menu_Item* Fl_Menu_Item::test_shortcut() const {
  const Fl_Menu_Item* m = this;
  const Fl_Menu_Item* ret = 0;
  if (m) for (; m->text; m = next_visible_or_not(m)) {
    if (m->active()) {
      // return immediately any match of an item in top level menu:
      if (Fl::test_shortcut(m->shortcut_)) return m;
      // if (Fl_Widget::test_shortcut(m->text)) return m;
      // only return matches from lower menu if nothing found in top menu:
      if (!ret && m->submenu()) {
	const Fl_Menu_Item* s =
	  (m->flags&FL_SUBMENU) ? m+1:(const Fl_Menu_Item*)m->user_data_;
	ret = s->test_shortcut();
      }
    }
  }
  return ret;
}

//
// End of "$Id$".
//

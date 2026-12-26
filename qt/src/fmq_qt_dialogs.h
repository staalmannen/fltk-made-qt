//
// fltk-made-qt: FLTK's file chooser patterns as Qt's name filters, for
// Fl_Native_File_Chooser_GTK.cxx and fl_file_dir.cxx (our versions, run
// through motif-on-qt's mq_file_dialog). Not an FLTK file.
//
// FLTK spells a filter "Name\t*.{cxx,h}" (Fl_Native_File_Chooser) or
// "Name (*.{cxx,h})" (Fl_File_Chooser), filters separated by '\n' or '\t';
// Qt wants "Name (*.cxx *.h)" separated by ";;", without braces.
//
#ifndef FMQ_QT_DIALOGS_H
#define FMQ_QT_DIALOGS_H

#include <string>
#include <string.h>
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/x.H>
#include <mq_dialogs.h>

// "*.{a,b}x" -> "*.ax *.bx", recursively, for every word of pats
static std::string fmq_expand_braces(const std::string &pat) {
  size_t open = pat.find('{');
  if (open == std::string::npos) return pat;
  size_t close = pat.find('}', open);
  if (close == std::string::npos) return pat;
  std::string head = pat.substr(0, open), tail = pat.substr(close + 1);
  std::string body = pat.substr(open + 1, close - open - 1), out;
  size_t start = 0;
  for (;;) {
    size_t comma = body.find(',', start);
    std::string alt = body.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
    if (!out.empty()) out += ' ';
    out += fmq_expand_braces(head + alt + tail);
    if (comma == std::string::npos) break;
    start = comma + 1;
  }
  return out;
}

static std::string fmq_expand_words(const std::string &pats) {
  std::string out, word;
  for (size_t i = 0; i <= pats.size(); i++) {
    if (i == pats.size() || pats[i] == ' ') {
      if (!word.empty()) { if (!out.empty()) out += ' '; out += fmq_expand_braces(word); }
      word.clear();
    } else word += pats[i];
  }
  return out;
}

// tabs: Fl_File_Chooser's form, where a tab separates filters (in
// Fl_Native_File_Chooser's a newline does, and a tab ends the name)
static std::string fmq_qt_filters(const char *fltk, bool tabs) {
  std::string out;
  if (!fltk || !*fltk) return out;
  std::string all(fltk), line;
  for (size_t i = 0; i <= all.size(); i++) {
    if (i < all.size() && all[i] != '\n' && !(tabs && all[i] == '\t')) {
      line += all[i];
      continue;
    }
    if (!line.empty()) {
      std::string name, pats;
      size_t tab = line.find('\t'), open = line.find('('), close = line.rfind(')');
      if (tab != std::string::npos) { name = line.substr(0, tab); pats = line.substr(tab + 1); }
      else if (open != std::string::npos && close != std::string::npos && open < close) {
        name = line.substr(0, open); pats = line.substr(open + 1, close - open - 1);
        while (!name.empty() && name[name.size() - 1] == ' ') name.erase(name.size() - 1);
      } else pats = line;
      pats = fmq_expand_words(pats);
      if (!out.empty()) out += ";;";
      out += name.empty() ? pats : name + " (" + pats + ")";
    }
    line.clear();
  }
  return out;
}

// the X window of the program's front window, for the dialog's parent
static Window fmq_parent_window() {
  Fl_Window *w = Fl::first_window();
  while (w && !w->shown()) w = Fl::next_window(w);
  return w ? fl_xid(w) : 0;
}

// runs the dialog as FLTK runs its own modal choosers: a popup menu's grab
// is let go meanwhile
static char *fmq_run_dialog(int mode, const char *title, const char *start,
                            const char *filters, int *filter) {
  fl_open_display();
  Fl_Window *grab = Fl::grab();
  if (grab) Fl::grab(0);
  char *r = mq_file_dialog(fl_display, fmq_parent_window(), mode, title, start,
                           filters && *filters ? filters : NULL, filter);
  if (grab) Fl::grab(grab);
  return r;
}

#endif

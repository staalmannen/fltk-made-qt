// "$Id$"
//
// FLTK native file chooser widget wrapper for GTK's GtkFileChooserDialog 
//
// Copyright 1998-2014 by Bill Spitzak and others.
// Copyright 2012 IMM
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     http://www.fltk.org/COPYING.php
//
// Please report all bugs and problems to:
//
//     http://www.fltk.org/str.php
//
// fltk-made-qt: this file replaces FLTK's Fl_Native_File_Chooser_GTK.cxx.
// FLTK hands Fl_Native_File_Chooser to Fl_GTK_File_Chooser when it finds
// GTK at run time; here that class runs Qt's file dialog instead, through
// motif-on-qt's mq_file_dialog (Fl::OPTION_FNFC_USES_GTK off brings
// FLTK's own chooser back). The class is
// declared in FL/Fl_Native_File_Chooser.H, unchanged; its GTK member names
// are kept: gtkw_slist holds the chosen names (char **).
//

#include <FL/x.H>
#include <stdlib.h>
#include "fmq_qt_dialogs.h"

int Fl_GTK_File_Chooser::did_find_GTK_libs = 0;

void Fl_GTK_File_Chooser::probe_for_GTK_libs(void) {
  did_find_GTK_libs = 1;   // fltk-made-qt: Qt's file dialog in GTK's place
}

Fl_GTK_File_Chooser::Fl_GTK_File_Chooser(int val) : Fl_FLTK_File_Chooser(-1)
{
  gtkw_ptr   = NULL;
  gtkw_slist = NULL;
  gtkw_count = 0;
  gtkw_filename = NULL;
  gtkw_title = NULL;
  _btype = val;
  previous_filter = NULL;
}

static void fmq_free_names(void *&names, unsigned &count) {
  char **v = (char **)names;
  for (unsigned i = 0; v && i < count; i++) free(v[i]);
  free(v);
  names = NULL;
  count = 0;
}

Fl_GTK_File_Chooser::~Fl_GTK_File_Chooser()
{
  fmq_free_names(gtkw_slist, gtkw_count);
  gtkw_title = strfree(gtkw_title);
}

void Fl_GTK_File_Chooser::type(int val) {
  _btype = val;
}

int Fl_GTK_File_Chooser::count() const {
  return gtkw_count;
}

const char *Fl_GTK_File_Chooser::filename() const
{
  return filename(0);
}

const char *Fl_GTK_File_Chooser::filename(int i) const
{
  if ((unsigned)i < gtkw_count) return ((char **)gtkw_slist)[i];
  return "";
}

void Fl_GTK_File_Chooser::title(const char *val)
{
  strfree(gtkw_title);
  gtkw_title = strnew(val);
}

const char* Fl_GTK_File_Chooser::title() const
{
  return gtkw_title;
}

// GTK callbacks in FLTK's version; nothing to do with Qt's dialog
void Fl_GTK_File_Chooser::changed_output_type(const char *) {}
int Fl_GTK_File_Chooser::custom_gtk_filter_function(const GtkFileFilterInfo*, Fl_GTK_File_Chooser::pair*) { return 0; }
void Fl_GTK_File_Chooser::free_pair(Fl_GTK_File_Chooser::pair *p) { delete p; }

int Fl_GTK_File_Chooser::show()
{
  return fl_gtk_chooser_wrapper();
}

// USE_FILTER_EXT: a saved name without extension gets the chosen filter's
// (when that filter is a single "*.ext")
static std::string fmq_filter_ext(const std::string &filters, int index) {
  size_t start = 0;
  for (int i = 0; i < index && start != std::string::npos; i++) {
    start = filters.find(";;", start);
    if (start != std::string::npos) start += 2;
  }
  if (start == std::string::npos) return "";
  std::string f = filters.substr(start, filters.find(";;", start) - start);
  size_t open = f.find('('), close = f.rfind(')');
  if (open != std::string::npos && close != std::string::npos) f = f.substr(open + 1, close - open - 1);
  if (f.compare(0, 2, "*.") || f.find_first_of(" *?[", 1) != std::string::npos) return "";
  return f.substr(1);
}

int Fl_GTK_File_Chooser::fl_gtk_chooser_wrapper()
{
  int mode;
  switch (_btype) {
    case Fl_Native_File_Chooser::BROWSE_DIRECTORY:
    case Fl_Native_File_Chooser::BROWSE_MULTI_DIRECTORY:
    case Fl_Native_File_Chooser::BROWSE_SAVE_DIRECTORY: mode = MQ_FILE_DIRECTORY; break;
    case Fl_Native_File_Chooser::BROWSE_MULTI_FILE: mode = MQ_FILE_OPEN_MANY; break;
    case Fl_Native_File_Chooser::BROWSE_SAVE_FILE:
      mode = MQ_FILE_SAVE;
      if (_options & Fl_Native_File_Chooser::SAVEAS_CONFIRM) mode |= MQ_FILE_CONFIRM_OVERWRITE;
      break;
    default: mode = MQ_FILE_OPEN; break;
  }

  // where it starts: the preset file in the directory, or the directory
  std::string start;
  if (_directory && *_directory) start = _directory;
  if (_preset_file && *_preset_file) {
    if (_preset_file[0] == '/' || start.empty()) start = _preset_file;
    else start += std::string("/") + _preset_file;
  }

  std::string filters = fmq_qt_filters(_filter, false);
  int filter = _filtvalue;
  char *r = fmq_run_dialog(mode, gtkw_title, start.empty() ? NULL : start.c_str(),
                           filters.c_str(), &filter);
  fmq_free_names(gtkw_slist, gtkw_count);
  if (!r) return 1;
  if (!filters.empty()) _filtvalue = filter;

  unsigned n = 0;
  for (const char *p = r; *p; p += strlen(p) + 1) n++;
  char **v = (char **)calloc(n, sizeof (char *));
  n = 0;
  for (const char *p = r; *p; p += strlen(p) + 1) {
    std::string name = p;
    if ((mode & MQ_FILE_MODE_MASK) == MQ_FILE_SAVE && (_options & Fl_Native_File_Chooser::USE_FILTER_EXT)
        && !strchr(fl_filename_name(p), '.'))
      name += fmq_filter_ext(filters, _filtvalue);
    v[n++] = strdup(name.c_str());
  }
  free(r);
  gtkw_slist = v;
  gtkw_count = n;
  return 0;
}

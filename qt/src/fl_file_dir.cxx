//
// "$Id$"
//
// File chooser widget for the Fast Light Tool Kit (FLTK).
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

#include "flstring.h"
#include <FL/filename.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/fl_ask.H>
// fltk-made-qt: fl_file_chooser() and fl_dir_chooser() run Qt's file
// dialog (motif-on-qt's mq_file_dialog)
#include <stdlib.h>
#include "fmq_qt_dialogs.h"


static void		(*current_callback)(const char*) = 0;
static const char	*current_label = fl_ok;


// fltk-made-qt: the last name chosen, where the next dialog starts
// when the program gives none (as Fl_File_Chooser keeps its value)
static char fmq_last[FL_PATH_MAX];

static char *fmq_chooser(int mode, const char *message, const char *pat,
                         const char *fname, int relative, char *retname, int size) {
  char start[FL_PATH_MAX];
  if (fname && *fname) strlcpy(start, fname, sizeof(start));
  else {
    strlcpy(start, fmq_last, sizeof(start));
    if (fname && !*fname) {           // "": the last directory, no name
      char *n = (char *)fl_filename_name(start);
      if (n) *n = 0;
    }
  }
  if (mode != MQ_FILE_DIRECTORY && current_label != fl_ok) mq_file_dialog_accept_label(current_label);
  std::string filters = fmq_qt_filters(pat, true);
  char *r = fmq_run_dialog(mode, message, *start ? start : NULL, filters.c_str(), NULL);
  if (!r) return 0;
  strlcpy(fmq_last, r, sizeof(fmq_last));
  free(r);
  if (current_callback) (*current_callback)(fmq_last);
  if (relative) {
    fl_filename_relative(retname, size, fmq_last);
    return retname;
  }
  strlcpy(retname, fmq_last, size);
  return retname;
}

/** \addtogroup  group_comdlg 
    @{ */

/** 
    Set the file chooser callback
    \note \#include <FL/Fl_File_Chooser.H>
    \relates Fl_File_Chooser
*/
void fl_file_chooser_callback(void (*cb)(const char*)) {
  current_callback = cb;
}


/** 
    Set the "OK" button label
    \note \#include <FL/Fl_File_Chooser.H>
    \relates Fl_File_Chooser
*/
void fl_file_chooser_ok_label(const char *l) {
  if (l) current_label = l;
  else current_label = fl_ok;
}

/** 
    Shows a file chooser dialog and gets a filename. 
    \note \#include <FL/Fl_File_Chooser.H>
    \image html Fl_File_Chooser.jpg 
    \image latex  Fl_File_Chooser.jpg "Fl_File_Chooser" width=12cm
    \param[in] message text in title bar
    \param[in] pat filename pattern filter
    \param[in] fname initial/default filename selection
    \param[in] relative 0 for absolute path name, relative path name otherwise
    \return the user selected filename, in absolute or relative format 
            or NULL if user cancels
    \relates Fl_File_Chooser
*/
char *					// O - Filename or NULL
fl_file_chooser(const char *message,	// I - Message in titlebar
                const char *pat,	// I - Filename pattern
		const char *fname,	// I - Initial filename selection
		int        relative) {	// I - 0 for absolute path
  static char	retname[FL_PATH_MAX];		// Returned filename

  // fltk-made-qt: Qt's file dialog
  return fmq_chooser(MQ_FILE_ANY, message, pat, fname, relative, retname, sizeof(retname));
}

/** Shows a file chooser dialog and gets a directory.
    \note \#include <FL/Fl_File_Chooser.H>
    \param[in] message title bar text
    \param[in] fname initial/default directory name
    \param[in] relative 0 for absolute path return, relative otherwise
    \return the directory path string chosen by the user or NULL if user cancels
    \relates Fl_File_Chooser
*/
char *					// O - Directory or NULL
fl_dir_chooser(const char *message,	// I - Message for titlebar
               const char *fname,	// I - Initial directory name
	       int        relative)	// I - 0 for absolute
{
  static char	retname[FL_PATH_MAX];		// Returned directory name

  // fltk-made-qt: Qt's file dialog
  return fmq_chooser(MQ_FILE_DIRECTORY, message, NULL, fname, relative, retname, sizeof(retname));
}
/** @} */


//
// End of "$Id$".
//

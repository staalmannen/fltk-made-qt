/*
 * What broke FLTK on motif-on-qt, checked through FLTK itself: a masked
 * pixmap drawn under a clip (FLTK walks the region's rectangles: Fl_Tree's
 * expanders), a pie of 90 degrees (rounded "plastic" boxes: a GC fills
 * pie slices, not chords), an image put with fl_draw_image (an XImage
 * FLTK fills in itself), and text sized from the core font list. Draws
 * into an offscreen and reads it back. Runs headless.
 */
#include <FL/Fl.H>
#include <FL/x.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Pixmap.H>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

static const int W = 80, H = 80;
static uchar *pixels;

static bool is (int x, int y, uchar r, uchar g, uchar b)
{
  const uchar *p = pixels + (y * W + x) * 3;
  return p[0] == r && p[1] == g && p[2] == b;
}

/* left half black, right half transparent */
static const char *const half[] = {
  "4 4 2 1", "# c #000000", ". c None",
  "##..", "##..", "##..", "##.."
};

int main ()
{
  fl_open_display ();
  Fl_Offscreen off = fl_create_offscreen (W, H);
  fl_begin_offscreen (off);
  fl_color (FL_WHITE);
  fl_rectf (0, 0, W, H);

  /* a masked pixmap inside a clip */
  Fl_Pixmap pm (half);
  fl_push_clip (0, 0, 40, 40);
  pm.draw (10, 10);
  fl_pop_clip ();

  /* a quarter pie pointing right: a chord would leave the part near the
   * centre empty */
  fl_color (FL_BLACK);
  fl_pie (20, 40, 31, 31, -45.0, 45.0);

  /* an RGB image */
  static const uchar rgb[] = { 255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 0 };
  fl_draw_image (rgb, 60, 60, 2, 2);

  pixels = fl_read_image (NULL, 0, 0, W, H);
  fl_end_offscreen ();
  CHECK (pixels);

  CHECK (is (10, 10, 0, 0, 0));          /* the pixmap's opaque half */
  CHECK (is (11, 13, 0, 0, 0));
  CHECK (is (13, 10, 255, 255, 255));    /* its transparent half */
  CHECK (is (44, 55, 0, 0, 0));          /* inside the pie, near its centre */
  CHECK (is (30, 55, 255, 255, 255));    /* left of the centre: outside */
  CHECK (is (60, 60, 255, 0, 0));
  CHECK (is (61, 60, 0, 255, 0));
  CHECK (is (60, 61, 0, 0, 255));

  /* text: a 14-pixel Helvetica from the core font names (the line height
     depends on the font fontconfig finds: 17 with DejaVu Sans, 21 with
     Nimbus Sans, whose Type 1 bounds are taller) */
  fl_font (FL_HELVETICA, 14);
  CHECK (fl_height () >= 14 && fl_height () <= 24);
  CHECK (fl_width ("MMMM") > fl_width ("iiii"));

  delete[] pixels;
  fl_delete_offscreen (off);
  printf ("drawing: ok\n");
  return 0;
}

# fltk-made-qt: the genuine FLTK 1.3 (fltk/, unmodified) built on
# motif-on-qt's Xlib, so FLTK programs run on Qt without X11.
#
#   cmake -B build && cmake --build build -j8 && ctest --test-dir build
#
# FLTK keeps its own autotools build, which builds in the source tree:
# CMake copies the tree into the build directory (that also puts the
# generated files' times in order, which a git checkout does not keep),
# configures it against motif-on-qt and builds it. motif-on-qt must be
# installed first (MOTIF_ON_QT_PREFIX, default /usr/local).
cmake_minimum_required (VERSION 3.16)
project (fltk-made-qt VERSION 1.3.11 LANGUAGES C CXX)

include (ExternalProject)
include (ProcessorCount)

set (MOTIF_ON_QT_PREFIX "/usr/local" CACHE PATH "where motif-on-qt is installed")
set (FMQ_LIBDIR "${CMAKE_INSTALL_PREFIX}/lib/fltk-made-qt" CACHE PATH
     "libraries, fltk-config and fluid")
set (FMQ_INCLUDEDIR "${CMAKE_INSTALL_PREFIX}/include/fltk-made-qt" CACHE PATH "FLTK headers (FL/)")

# ---- motif-on-qt's Xlib, never the system one ----
# motif-on-qt.pc names its private library directory, wherever the
# distribution put it (lib, lib64, lib/<multiarch>); its pkgconfig/ holds
# x11.pc for motif-on-qt's link scripts
find_package (PkgConfig REQUIRED)
set (ENV{PKG_CONFIG_PATH} "${MOTIF_ON_QT_PREFIX}/lib/pkgconfig:${MOTIF_ON_QT_PREFIX}/lib/motif-on-qt/pkgconfig:$ENV{PKG_CONFIG_PATH}")
pkg_get_variable (MQ_PC_LIBDIR motif-on-qt libdir)
if (MQ_PC_LIBDIR)
  set (ENV{PKG_CONFIG_PATH} "${MQ_PC_LIBDIR}/pkgconfig:$ENV{PKG_CONFIG_PATH}")
endif ()
pkg_check_modules (MQ_X11 REQUIRED x11)
pkg_get_variable (MQ_LIBDIR x11 libdir)
pkg_get_variable (MQ_INCLUDEDIR x11 includedir)
if (NOT EXISTS "${MQ_LIBDIR}/libmotif-on-qt.a")
  message (FATAL_ERROR "x11.pc is not motif-on-qt's (${MQ_LIBDIR}): install motif-on-qt "
                       "or set MOTIF_ON_QT_PREFIX")
endif ()
message (STATUS "motif-on-qt Xlib: ${MQ_LIBDIR}")

# FLTK's Makefiles want GNU make (make is BSD make on some systems)
find_program (FLTK_MAKE NAMES gmake make REQUIRED)

ProcessorCount (NCPU)
if (NCPU EQUAL 0)
  set (NCPU 4)
endif ()

set (FLTK_SRC "${CMAKE_BINARY_DIR}/fltk-src")

# qt/ holds our versions of a few FLTK source files, laid over the copy:
# Qt's look, menus, tooltips and dialogs under FLTK's API.

# Static only (FLTK's default): a shared libfltk would carry its own copy
# of the static motif-on-qt. X extensions and OpenGL are off: motif-on-qt
# implements core Xlib. The system's libjpeg, libpng and zlib are used when
# present, as distributions build FLTK: FLTK's bundled copies rename their
# symbols (fltk_z_...) but install their headers under FL/images, which
# fltk-config puts on the include path, so a program that includes
# <zlib.h> itself (Dillo) would get the renamed one. Without them (or with
# -DFMQ_BUNDLED_IMAGE_LIBS=ON) the bundled copies are built.
find_package (ZLIB QUIET)
find_package (PNG QUIET)
find_package (JPEG QUIET)
if (ZLIB_FOUND AND PNG_FOUND AND JPEG_FOUND)
  set (FMQ_BUNDLED_DEFAULT OFF)
else ()
  set (FMQ_BUNDLED_DEFAULT ON)
endif ()
option (FMQ_BUNDLED_IMAGE_LIBS "FLTK's bundled jpeg, png and zlib" ${FMQ_BUNDLED_DEFAULT})
if (FMQ_BUNDLED_IMAGE_LIBS)
  set (FMQ_IMAGE_CONFIGURE --enable-localjpeg --enable-localpng --enable-localzlib)
  set (FMQ_IMAGE_LIBS "${FLTK_SRC}/lib/libfltk_png.a" "${FLTK_SRC}/lib/libfltk_jpeg.a"
                      "${FLTK_SRC}/lib/libfltk_z.a")
  set (FMQ_IMAGE_BYPRODUCTS ${FMQ_IMAGE_LIBS})
  message (STATUS "jpeg, png, zlib: FLTK's bundled copies")
else ()
  set (FMQ_IMAGE_CONFIGURE --disable-localjpeg --disable-localpng --disable-localzlib)
  set (FMQ_IMAGE_LIBS ${PNG_LIBRARIES} ${JPEG_LIBRARIES} ${ZLIB_LIBRARIES})
  message (STATUS "jpeg, png, zlib: the system's")
endif ()

set (FLTK_CONFIGURE
  ./configure
  "CPPFLAGS=-I${MQ_INCLUDEDIR}" "LDFLAGS=-L${MQ_LIBDIR}"
  --x-includes=${MQ_INCLUDEDIR} --x-libraries=${MQ_LIBDIR}
  --disable-xft --disable-xinerama --disable-xdbe --disable-xfixes
  --disable-xcursor --disable-xrender --disable-gl
  ${FMQ_IMAGE_CONFIGURE}
  --prefix=${CMAKE_INSTALL_PREFIX}
  --libdir=${FMQ_LIBDIR} --bindir=${FMQ_LIBDIR}/bin
  --includedir=${FMQ_INCLUDEDIR}
  --datarootdir=${CMAKE_INSTALL_PREFIX}/share/fltk-made-qt
  --mandir=${CMAKE_INSTALL_PREFIX}/share/fltk-made-qt/man)

ExternalProject_Add (fltk
  DOWNLOAD_COMMAND ""
  SOURCE_DIR "${FLTK_SRC}"
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND
    ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}/fltk -DDST=${FLTK_SRC}
                     -P ${CMAKE_SOURCE_DIR}/cmake/copy-autotools-tree.cmake
    COMMAND ${FLTK_CONFIGURE}
  BUILD_COMMAND
    ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}/fltk -DDST=${FLTK_SRC}
                     -DOVERLAY=${CMAKE_SOURCE_DIR}/qt
                     -P ${CMAKE_SOURCE_DIR}/cmake/overlay.cmake
    COMMAND ${FLTK_MAKE} -j${NCPU}
  INSTALL_COMMAND ""
  # the tests link them; Ninja must know the sub-build makes them
  BUILD_BYPRODUCTS "${FLTK_SRC}/lib/libfltk.a" "${FLTK_SRC}/lib/libfltk_images.a"
                   "${FLTK_SRC}/lib/libfltk_forms.a" ${FMQ_IMAGE_BYPRODUCTS}
  BUILD_ALWAYS 1
  LOG_CONFIGURE 1)

# "cmake --install build" runs FLTK's own make install (DESTDIR honoured)
install (CODE "execute_process (COMMAND ${FLTK_MAKE} install \"DESTDIR=\$ENV{DESTDIR}\" WORKING_DIRECTORY \"${FLTK_SRC}\" RESULT_VARIABLE rc)
               if (rc)
                 message (FATAL_ERROR \"make install failed\")
               endif ()")

# fltk-made-qt-env: build an FLTK program against this FLTK (fltk-config
# first on PATH, the headers and both libraries' directories in the flags)
configure_file (cmake/fltk-made-qt-env.in ${CMAKE_BINARY_DIR}/fltk-made-qt-env @ONLY)
install (PROGRAMS ${CMAKE_BINARY_DIR}/fltk-made-qt-env DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)

# ---- tests ----
enable_testing ()
set (FLTK_LIBS "${FLTK_SRC}/lib/libfltk_images.a" ${FMQ_IMAGE_LIBS} "${FLTK_SRC}/lib/libfltk.a"
     -L${MQ_LIBDIR} -lX11 -lXext pthread dl m)

add_executable (drawing tests/drawing.cxx)
add_dependencies (drawing fltk)
target_include_directories (drawing PRIVATE "${FLTK_SRC}")
target_link_libraries (drawing PRIVATE ${FLTK_LIBS})
add_test (NAME drawing COMMAND drawing)
set_tests_properties (drawing PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)

add_executable (filechooser tests/filechooser.cxx)
add_dependencies (filechooser fltk)
target_include_directories (filechooser PRIVATE "${FLTK_SRC}")
target_link_libraries (filechooser PRIVATE ${FLTK_LIBS})
set (FC_DIR "${CMAKE_BINARY_DIR}/filechooser-dir")
file (MAKE_DIRECTORY "${FC_DIR}/sub")
file (TOUCH "${FC_DIR}/a.txt" "${FC_DIR}/b.txt")
add_test (NAME filechooser COMMAND filechooser "${FC_DIR}")
set_tests_properties (filechooser PROPERTIES TIMEOUT 60 ENVIRONMENT
  "QT_QPA_PLATFORM=offscreen;MOTIFQT_SCRIPT=wait 800\\;file a.txt\\;wait 500\\;file \"a.txt\" \"b.txt\"\\;wait 500\\;file notes\\;wait 500\\;file sub\\;wait 500\\;file\\;wait 500\\;file b.txt\\;wait 500\\;file a.txt\\;wait 500\\;file sub")
add_executable (dialogs tests/dialogs.cxx)
add_dependencies (dialogs fltk)
target_include_directories (dialogs PRIVATE "${FLTK_SRC}")
target_link_libraries (dialogs PRIVATE ${FLTK_LIBS})
add_test (NAME dialogs COMMAND dialogs)
set_tests_properties (dialogs PROPERTIES TIMEOUT 60 ENVIRONMENT
  "QT_QPA_PLATFORM=offscreen;MOTIFQT_SCRIPT=wait 800\\;dialog don't save\\;wait 400\\;dialog yes\\;wait 400\\;dialog\\;wait 400\\;dialog\\;wait 400\\;dialog close\\;wait 400\\;dialog close\\;wait 400\\;dialog Grace Hopper\\;wait 400\\;dialog\\;wait 400\\;dialog #123456\\;wait 400\\;dialog")
add_executable (menus tests/menus.cxx)
add_dependencies (menus fltk)
target_include_directories (menus PRIVATE "${FLTK_SRC}")
target_link_libraries (menus PRIVATE ${FLTK_LIBS})
add_test (NAME menus COMMAND menus)
set_tests_properties (menus PROPERTIES TIMEOUT 60 ENVIRONMENT
  "QT_QPA_PLATFORM=offscreen;MOTIFQT_SCRIPT=wait 800\;popup Recent/a.txt\;wait 400\;key Right\;wait 300\;popup wrap\;wait 400\;key Right\;wait 300\;popup right\;wait 400\;popup large\;wait 400\;popup paste\;wait 400\;popup")
add_executable (look tests/look.cxx)
add_dependencies (look fltk)
target_include_directories (look PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (look PRIVATE ${FLTK_LIBS})
add_test (NAME look COMMAND look)
set_tests_properties (look PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable (tooltips tests/tooltips.cxx)
add_dependencies (tooltips fltk)
target_include_directories (tooltips PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (tooltips PRIVATE ${FLTK_LIBS})
add_test (NAME tooltips COMMAND tooltips)
set_tests_properties (tooltips PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable (inputs tests/inputs.cxx)
add_dependencies (inputs fltk)
target_include_directories (inputs PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (inputs PRIVATE ${FLTK_LIBS})
add_test (NAME inputs COMMAND inputs)
set_tests_properties (inputs PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable (textedit tests/textedit.cxx)
add_dependencies (textedit fltk)
target_include_directories (textedit PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (textedit PRIVATE ${FLTK_LIBS})
add_test (NAME textedit COMMAND textedit)
set_tests_properties (textedit PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable (trees tests/trees.cxx)
add_dependencies (trees fltk)
target_include_directories (trees PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (trees PRIVATE ${FLTK_LIBS})
add_test (NAME trees COMMAND trees)
set_tests_properties (trees PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable (browsers tests/browsers.cxx)
add_dependencies (browsers fltk)
target_include_directories (browsers PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (browsers PRIVATE ${FLTK_LIBS})
add_test (NAME browsers COMMAND browsers)
set_tests_properties (browsers PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_executable (nortti tests/nortti.cxx)
add_dependencies (nortti fltk)
target_compile_options (nortti PRIVATE -fno-rtti)
target_include_directories (nortti PRIVATE "${FLTK_SRC}" "${MQ_INCLUDEDIR}")
target_link_libraries (nortti PRIVATE ${FLTK_LIBS})
add_test (NAME nortti COMMAND nortti)
set_tests_properties (nortti PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# fluid and FLTK's test programs start, draw and quit headless
set (SMOKE fluid/fluid)
foreach (t adjuster animated arc ask bitmap blocks boxtype browser button buttons
           checkers clock colbrowser color_chooser cursor curve demo device doublebuffer
           editor fast_slow file_chooser fonts forms hello help icon iconize image
           inactive input input_choice keyboard label line_style list_visuals mandelbrot
           menubar message minimum native-filechooser navigation offscreen output
           overlay pack pixmap pixmap_browser preferences radio resize resizebox
           rotated_text scroll subwindow sudoku symbols table tabs threads tile
           tiled_image tree twowin unittests utf8 valuators windowfocus)
  list (APPEND SMOKE test/${t})
endforeach ()
file (MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/test-home")
foreach (p ${SMOKE})
  get_filename_component (n "${p}" NAME)
  add_test (NAME smoke_${n} COMMAND "${FLTK_SRC}/${p}" WORKING_DIRECTORY "${FLTK_SRC}/test")
  set_tests_properties (smoke_${n} PROPERTIES TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;HOME=${CMAKE_BINARY_DIR}/test-home;MOTIFQT_SCRIPT=wait 1000\\;quit")
endforeach ()

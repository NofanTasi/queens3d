cmake_minimum_required(VERSION 3.16)
project(queens3d VERSION 2.0.0 DESCRIPTION "Rotating 3D view of n^2 non-attacking queens" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(APPLE AND NOT DEFINED WrapOpenGL_AGL)
  # Some Qt 6 releases force "-framework AGL" at link time, but recent macOS SDKs no longer provide a linkable AGL
  # ("ld: framework 'AGL' not found").  AGL is obsolete, so always give Qt's FindWrapOpenGL the OpenGL framework
  # instead (it is linked anyway).  A pre-set value is also respected by find_library() inside Qt's module.
  find_library(QUEENS3D_GL_FW OpenGL)
  if(QUEENS3D_GL_FW)
    set(WrapOpenGL_AGL "${QUEENS3D_GL_FW}" CACHE FILEPATH "AGL replacement (AGL is gone from recent SDKs)" FORCE)
  endif()
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
  # Belt and braces: drop any AGL entry that still ended up on Qt's OpenGL wrapper target.
  get_target_property(_queens_gl_libs WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
  if(_queens_gl_libs)
    list(FILTER _queens_gl_libs EXCLUDE REGEX "(^|/)AGL\\.framework$")
    list(FILTER _queens_gl_libs EXCLUDE REGEX "^-framework AGL$")
    set_property(TARGET WrapOpenGL::WrapOpenGL PROPERTY INTERFACE_LINK_LIBRARIES "${_queens_gl_libs}")
  endif()
endif()
include(GNUInstallDirs)

# WIN32 -> GUI subsystem on Windows, MACOSX_BUNDLE -> .app on macOS (both ignored elsewhere)
add_executable(queens3d WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(queens3d PRIVATE Qt6::Widgets)
target_compile_definitions(queens3d PRIVATE QUEENS3D_VERSION="${PROJECT_VERSION}")
if(MSVC)
  target_compile_options(queens3d PRIVATE /W3 /permissive-)
else()
  target_compile_options(queens3d PRIVATE -Wall -Wextra)
endif()

if(WIN32)
  target_sources(queens3d PRIVATE packaging/windows/queens3d.rc)
endif()
if(APPLE)
  set(QUEENS_ICNS ${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/queens3d.icns)
  set_source_files_properties(${QUEENS_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
  target_sources(queens3d PRIVATE ${QUEENS_ICNS})
  set_target_properties(queens3d PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "3D Queens"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.example.queens3d"
    MACOSX_BUNDLE_ICON_FILE "queens3d.icns"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}")
endif()

# ---- smoke test: render one frame with the headless Qt platform
enable_testing()
add_test(NAME render_frame COMMAND queens3d --grab ${CMAKE_BINARY_DIR}/test_frame.png --window-size 640x480)
set_tests_properties(render_frame PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# ---- install
install(TARGETS queens3d
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE  DESTINATION .)
if(UNIX AND NOT APPLE)
  install(FILES packaging/linux/queens3d.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
  install(FILES packaging/icons/queens3d.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
  install(FILES packaging/icons/queens3d-48.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/48x48/apps RENAME queens3d.png)
  install(FILES packaging/icons/queens3d-256.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME queens3d.png)
  install(FILES README.md LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()

# ---- CPack: deb / rpm / tarball on Linux (Windows and macOS packages come from packaging/*/build.*)
set(CPACK_PACKAGE_NAME "queens3d")
set(CPACK_PACKAGE_VENDOR "queens3d")
set(CPACK_PACKAGE_CONTACT "maintainer@example.invalid")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_STRIP_FILES ON)
if(UNIX AND NOT APPLE)
  set(CPACK_GENERATOR "DEB;RPM;TGZ")
  set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_CONTACT}")
  set(CPACK_DEBIAN_PACKAGE_SECTION "science")
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
  set(CPACK_RPM_PACKAGE_LICENSE "MIT")
  set(CPACK_RPM_PACKAGE_GROUP "Amusements/Graphics")
  set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
  set(CPACK_RPM_PACKAGE_AUTOREQ ON)
  set(CPACK_RPM_SPEC_MORE_DEFINE "%define _build_id_links none")
  set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
endif()
include(CPack)

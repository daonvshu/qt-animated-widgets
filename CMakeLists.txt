cmake_minimum_required(VERSION 3.21)

project(AnimatedWidgets VERSION 0.1.0 LANGUAGES CXX)

option(BUILD_EXAMPLES "Build example applications" ON)
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_DESIGNER_PLUGIN "Build the Qt Designer widget plugin" ON)
option(BUILD_STYLE_EDITOR "Build the QWidget style editor and its plugins" ON)
option(ANIMATEDWIDGETS_ENABLE_INSTALL "Enable install and package export rules" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(GNUInstallDirs)

if(MSVC)
    add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/utf-8>")
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Svg)
find_package(SmoothScrollbar QUIET CONFIG)

add_library(AnimatedWidgetsCore
    include/animatedwidgets/core/animationspec.h
    include/animatedwidgets/core/animationcontroller.h
    src/animatedwidgets/core/animationcontroller.cpp
    include/animatedwidgets/core/valuetransition.h
    src/animatedwidgets/core/valuetransition.cpp
)
add_library(AnimatedWidgets::Core ALIAS AnimatedWidgetsCore)
target_include_directories(AnimatedWidgetsCore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(AnimatedWidgetsCore PUBLIC Qt${QT_VERSION_MAJOR}::Core)

add_library(AnimatedWidgetsStyle
    include/animatedwidgets/style/colorpalette.h
    include/animatedwidgets/style/widgettheme.h
    src/animatedwidgets/style/colorpalette.cpp
    src/animatedwidgets/style/widgettheme.cpp
)
add_library(AnimatedWidgets::Style ALIAS AnimatedWidgetsStyle)
target_include_directories(AnimatedWidgetsStyle PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(AnimatedWidgetsStyle PUBLIC AnimatedWidgetsCore Qt${QT_VERSION_MAJOR}::Gui)

add_library(AnimatedWidgetsStyleEditorApi INTERFACE)
add_library(AnimatedWidgets::StyleEditorApi ALIAS AnimatedWidgetsStyleEditorApi)
set_target_properties(AnimatedWidgetsStyleEditorApi PROPERTIES EXPORT_NAME StyleEditorApi)
target_include_directories(AnimatedWidgetsStyleEditorApi INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(AnimatedWidgetsStyleEditorApi INTERFACE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Widgets
)

add_library(AnimatedWidgetsWidgets
    include/animatedwidgets/namespacealias.h
    include/animatedwidgets/glass/glassstyle.h
    include/animatedwidgets/glass/glasssurface.h
    src/animatedwidgets/glass/glasssurface.cpp
    src/animatedwidgets/glass/internal/backdrop.h
    src/animatedwidgets/glass/internal/backdrop.cpp
    src/animatedwidgets/glass/internal/blurprocessor.h
    src/animatedwidgets/glass/internal/blurprocessor.cpp
    include/animatedwidgets/containers/cardbox.h
    src/animatedwidgets/containers/cardbox.cpp
    include/animatedwidgets/labels/labelbase.h
    src/animatedwidgets/labels/labelbase.cpp
    include/animatedwidgets/labels/iconlabel.h
    src/animatedwidgets/labels/iconlabel.cpp
    include/animatedwidgets/labels/clickableiconlabel.h
    src/animatedwidgets/labels/clickableiconlabel.cpp
    include/animatedwidgets/labels/multilinelabel.h
    src/animatedwidgets/labels/multilinelabel.cpp
    include/animatedwidgets/labels/marqueelabel.h
    src/animatedwidgets/labels/marqueelabel.cpp
    src/animatedwidgets/labels/internal/labellayoututils.h
    src/animatedwidgets/labels/internal/iconlabelcontent.h
    include/animatedwidgets/calendars/calendarstyle.h
    src/animatedwidgets/calendars/calendarstyle.cpp
    src/animatedwidgets/calendars/internal/calendarstyleutils.h
    src/animatedwidgets/calendars/internal/calendarstyleutils.cpp
    src/animatedwidgets/calendars/internal/calendardateitemdelegate.cpp
    src/animatedwidgets/calendars/internal/calendardateitemdelegate.h
    src/animatedwidgets/calendars/calendardaterangeselectpopup.cpp
    include/animatedwidgets/calendars/calendardaterangeselectpopup.h
    src/animatedwidgets/calendars/calendardateselector.cpp
    include/animatedwidgets/calendars/calendardateselector.h
    src/animatedwidgets/calendars/calendardateselectpopup.cpp
    include/animatedwidgets/calendars/calendardateselectpopup.h
    src/animatedwidgets/calendars/calendardatetimeselectpopup.cpp
    include/animatedwidgets/calendars/calendardatetimeselectpopup.h
    src/animatedwidgets/calendars/calendarmonthselector.cpp
    include/animatedwidgets/calendars/calendarmonthselector.h
    src/animatedwidgets/calendars/calendarmonthselectpopup.cpp
    include/animatedwidgets/calendars/calendarmonthselectpopup.h
    include/animatedwidgets/calendars/calendarsectiondata.h
    src/animatedwidgets/calendars/internal/calendartimeitemstyledelegate.cpp
    src/animatedwidgets/calendars/internal/calendartimeitemstyledelegate.h
    src/animatedwidgets/calendars/calendartimeselector.cpp
    include/animatedwidgets/calendars/calendartimeselector.h
    src/animatedwidgets/calendars/calendaryearselector.cpp
    include/animatedwidgets/calendars/calendaryearselector.h
    src/animatedwidgets/calendars/calendaryearselectpopup.cpp
    include/animatedwidgets/calendars/calendaryearselectpopup.h
    src/animatedwidgets/calendars/resources/calendars.qrc
    src/animatedwidgets/calendars/internal/calendardateutils.h
    src/animatedwidgets/calendars/internal/calendardateutils.cpp
    include/animatedwidgets/popups/shadowwidget.h
    src/animatedwidgets/popups/shadowwidget.cpp
    include/animatedwidgets/popups/basepopupdlg.h
    src/animatedwidgets/popups/basepopupdlg.cpp
    include/animatedwidgets/popups/popupanimation.h
    src/animatedwidgets/popups/popupanimation.cpp
    include/animatedwidgets/popups/fadeslidepopupanimation.h
    src/animatedwidgets/popups/fadeslidepopupanimation.cpp
    include/animatedwidgets/popups/popupmenustyle.h
    src/animatedwidgets/popups/internal/popupdismissfilter.h
    src/animatedwidgets/popups/internal/popupdismissfilter.cpp
    include/animatedwidgets/popups/popupmenuitem.h
    include/animatedwidgets/popups/popupmenunode.h
    src/animatedwidgets/popups/popupmenunode.cpp
    src/animatedwidgets/popups/resources/popups.qrc
    include/animatedwidgets/popups/popupmenurowtype.h
    include/animatedwidgets/popups/popupmenugroup.h
    include/animatedwidgets/popups/popupmenufiltermodel.h
    src/animatedwidgets/popups/popupmenufiltermodel.cpp
    include/animatedwidgets/popups/searchpopupmenu.h
    src/animatedwidgets/popups/searchpopupmenu.cpp
    include/animatedwidgets/popups/defaultpopupmenumodel.h
    src/animatedwidgets/popups/defaultpopupmenumodel.cpp
    include/animatedwidgets/popups/groupedpopupmenumodel.h
    src/animatedwidgets/popups/groupedpopupmenumodel.cpp
    include/animatedwidgets/popups/popupmenuliststyle.h
    src/animatedwidgets/popups/internal/popupmenuviewportclip.h
    src/animatedwidgets/popups/internal/popupmenuviewportclip.cpp
    include/animatedwidgets/popups/defaultpopupmenuliststyle.h
    src/animatedwidgets/popups/defaultpopupmenuliststyle.cpp
    include/animatedwidgets/popups/defaultpopupmenustyle.h
    src/animatedwidgets/popups/defaultpopupmenustyle.cpp
    include/animatedwidgets/popups/popupmenuitemdelegate.h
    src/animatedwidgets/popups/popupmenuitemdelegate.cpp
    include/animatedwidgets/popups/popupmenu.h
    src/animatedwidgets/popups/popupmenu.cpp
    include/animatedwidgets/popups/treepopupmenu.h
    src/animatedwidgets/popups/treepopupmenu.cpp
    include/animatedwidgets/buttons/buttoncontentoptions.h
    include/animatedwidgets/buttons/animatedbuttonbase.h
    src/animatedwidgets/buttons/animatedbuttonbase.cpp
    include/animatedwidgets/buttons/buttonstate.h
    include/animatedwidgets/buttons/buttonstatestyle.h
    include/animatedwidgets/utils/buttonstatecolors.h
    src/animatedwidgets/utils/buttonstatecolors.cpp
    src/animatedwidgets/utils/inputcontextmenu.h
    src/animatedwidgets/utils/inputcontextmenu.cpp
    src/animatedwidgets/utils/textsearchutils.h
    src/animatedwidgets/utils/textsearchutils.cpp
    src/animatedwidgets/popups/internal/popupmenuitemdata.h
    src/animatedwidgets/popups/internal/popupmenuresources.h
    src/animatedwidgets/utils/widgetresources.h
    include/animatedwidgets/utils/smoothscrolling.h
    src/animatedwidgets/utils/smoothscrolling.cpp
    src/animatedwidgets/utils/treemodelutils.h
    src/animatedwidgets/utils/treemodelutils.cpp
    src/animatedwidgets/comboboxes/internal/combocreationutils.h
    src/animatedwidgets/comboboxes/internal/combocreationutils.cpp
    src/animatedwidgets/popups/internal/popupmenuitemdata.cpp
    include/animatedwidgets/utils/paintutils.h
    include/animatedwidgets/utils/buttonpainter.h
    src/animatedwidgets/utils/buttonpainter.cpp
    include/animatedwidgets/utils/colortransitionutils.h
    src/animatedwidgets/utils/colortransitionutils.cpp
    include/animatedwidgets/utils/widgetmarginutils.h
    include/animatedwidgets/utils/iconpainter.h
    include/animatedwidgets/utils/iconspin.h
    src/animatedwidgets/utils/iconspin.cpp
    src/animatedwidgets/utils/iconpainter.cpp
    include/animatedwidgets/buttons/checkableiconpainter.h
    src/animatedwidgets/buttons/checkableiconpainter.cpp
    src/animatedwidgets/buttons/internal/checkableiconanimator.h
    src/animatedwidgets/buttons/internal/checkableiconanimator.cpp
    include/animatedwidgets/buttons/radiobutton.h
    src/animatedwidgets/buttons/radiobutton.cpp
    include/animatedwidgets/buttons/checkbox.h
    src/animatedwidgets/buttons/checkbox.cpp
    include/animatedwidgets/buttons/filledbutton.h
    src/animatedwidgets/buttons/filledbutton.cpp
    include/animatedwidgets/buttons/outlinebutton.h
    src/animatedwidgets/buttons/outlinebutton.cpp
    include/animatedwidgets/buttons/borderedbutton.h
    src/animatedwidgets/buttons/borderedbutton.cpp
    include/animatedwidgets/buttons/hoverbutton.h
    src/animatedwidgets/buttons/hoverbutton.cpp
    include/animatedwidgets/buttons/fillediconbutton.h
    src/animatedwidgets/buttons/fillediconbutton.cpp
    include/animatedwidgets/buttons/outlineiconbutton.h
    src/animatedwidgets/buttons/outlineiconbutton.cpp
    include/animatedwidgets/buttons/borderediconbutton.h
    src/animatedwidgets/buttons/borderediconbutton.cpp
    include/animatedwidgets/buttons/hovericonbutton.h
    src/animatedwidgets/buttons/hovericonbutton.cpp
    include/animatedwidgets/buttons/variantbuttons.h
    include/animatedwidgets/switches/switch.h
    src/animatedwidgets/switches/switch.cpp
    include/animatedwidgets/progressbars/progressbarstyle.h
    include/animatedwidgets/progressbars/progressbar.h
    src/animatedwidgets/progressbars/progressbar.cpp
    include/animatedwidgets/progressbars/progressbar2.h
    src/animatedwidgets/progressbars/progressbar2.cpp
    include/animatedwidgets/sliders/sliderstyle.h
    include/animatedwidgets/sliders/slider.h
    src/animatedwidgets/sliders/slider.cpp
    include/animatedwidgets/sliders/slider2.h
    src/animatedwidgets/sliders/slider2.cpp
    include/animatedwidgets/sliders/rangeslider.h
    src/animatedwidgets/sliders/rangeslider.cpp
    src/animatedwidgets/sliders/internal/slidermath.h
    src/animatedwidgets/sliders/internal/slidermath.cpp
    src/animatedwidgets/sliders/internal/sliderpainter.h
    src/animatedwidgets/sliders/internal/sliderpainter.cpp
    src/animatedwidgets/sliders/internal/slidertooltip.h
    src/animatedwidgets/sliders/internal/slidertooltip.cpp
    include/animatedwidgets/scrollbars/scrollbarstyle.h
    include/animatedwidgets/scrollbars/scrollbar.h
    src/animatedwidgets/scrollbars/scrollbar.cpp
    include/animatedwidgets/scrollbars/overlayscrollbar.h
    src/animatedwidgets/scrollbars/overlayscrollbar.cpp
    src/animatedwidgets/scrollbars/internal/scrollbarhandleanimation.h
    src/animatedwidgets/scrollbars/internal/scrollbarhandleanimation.cpp
    include/animatedwidgets/inputs/lineedit.h
    src/animatedwidgets/inputs/lineedit.cpp
    include/animatedwidgets/inputs/searchlineedit.h
    src/animatedwidgets/inputs/searchlineedit.cpp
    include/animatedwidgets/inputs/compositeinputbase.h
    src/animatedwidgets/inputs/compositeinputbase.cpp
    src/animatedwidgets/inputs/internal/multilineinputappearance.h
    src/animatedwidgets/inputs/internal/multilineinputappearance.cpp
    include/animatedwidgets/inputs/plaintextedit.h
    src/animatedwidgets/inputs/plaintextedit.cpp
    include/animatedwidgets/inputs/textedit.h
    src/animatedwidgets/inputs/textedit.cpp
    include/animatedwidgets/inputs/textbrowser.h
    src/animatedwidgets/inputs/textbrowser.cpp
    src/animatedwidgets/inputs/internal/spinboxappearance.h
    src/animatedwidgets/inputs/internal/spinboxappearance.cpp
    include/animatedwidgets/inputs/spinbox.h
    src/animatedwidgets/inputs/spinbox.cpp
    include/animatedwidgets/inputs/doublespinbox.h
    src/animatedwidgets/inputs/doublespinbox.cpp
    include/animatedwidgets/inputs/iconlineedit.h
    src/animatedwidgets/inputs/iconlineedit.cpp
    include/animatedwidgets/inputs/passwordlineedit.h
    src/animatedwidgets/inputs/passwordlineedit.cpp
    include/animatedwidgets/inputs/compositelineedit.h
    src/animatedwidgets/inputs/compositelineedit.cpp
    include/animatedwidgets/inputs/compositeplaintextedit.h
    src/animatedwidgets/inputs/compositeplaintextedit.cpp
    include/animatedwidgets/inputs/compositespinbox.h
    src/animatedwidgets/inputs/compositespinbox.cpp
    include/animatedwidgets/inputs/compositedoublespinbox.h
    src/animatedwidgets/inputs/compositedoublespinbox.cpp
    include/animatedwidgets/comboboxes/combobox.h
    src/animatedwidgets/comboboxes/combobox.cpp
    include/animatedwidgets/comboboxes/searchcombobox.h
    src/animatedwidgets/comboboxes/searchcombobox.cpp
    include/animatedwidgets/comboboxes/treecombobox.h
    src/animatedwidgets/comboboxes/treecombobox.cpp
    include/animatedwidgets/comboboxes/hierarchicalcombobox.h
    src/animatedwidgets/comboboxes/hierarchicalcombobox.cpp
    include/animatedwidgets/comboboxes/cascadercombobox.h
    src/animatedwidgets/comboboxes/cascadercombobox.cpp
    include/animatedwidgets/popups/cascaderpopupmenu.h
    src/animatedwidgets/popups/cascaderpopupmenu.cpp
    include/animatedwidgets/popups/cascadercolumnview.h
    src/animatedwidgets/popups/cascadercolumnview.cpp
    src/animatedwidgets/popups/internal/cascaderitemdelegate.h
    src/animatedwidgets/popups/internal/cascaderitemdelegate.cpp
    include/animatedwidgets/comboboxes/creatablecombobox.h
    src/animatedwidgets/comboboxes/creatablecombobox.cpp
    src/animatedwidgets/comboboxes/internal/treepopupmodel.h
    src/animatedwidgets/comboboxes/internal/treepopupmodel.cpp
    include/animatedwidgets/comboboxes/multiselectcombobox.h
    src/animatedwidgets/comboboxes/multiselectcombobox.cpp
    include/animatedwidgets/tags/tagstyle.h
    include/animatedwidgets/tags/tagwidget.h
    src/animatedwidgets/tags/tagwidget.cpp
    include/animatedwidgets/comboboxes/combolistpopup.h
    src/animatedwidgets/comboboxes/combolistpopup.cpp
    include/animatedwidgets/comboboxes/combopopupmodel.h
    src/animatedwidgets/comboboxes/combopopupmodel.cpp
    include/animatedwidgets/comboboxes/compositecombobox.h
    src/animatedwidgets/comboboxes/compositecombobox.cpp
    src/animatedwidgets/comboboxes/resources/comboboxes.qrc
    src/animatedwidgets/inputs/resources/inputs.qrc
)
add_library(AnimatedWidgets::Widgets ALIAS AnimatedWidgetsWidgets)
target_include_directories(AnimatedWidgetsWidgets PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(AnimatedWidgetsWidgets PUBLIC
    AnimatedWidgetsStyle
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
)

set(animatedwidgets_glass_avx2_option "")
if(MSVC)
    set(animatedwidgets_glass_avx2_option /arch:AVX2)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    set(animatedwidgets_glass_avx2_option -mavx2)
endif()
if(animatedwidgets_glass_avx2_option)
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state()
    string(APPEND CMAKE_REQUIRED_FLAGS " ${animatedwidgets_glass_avx2_option}")
    check_cxx_source_compiles([=[
        #include <immintrin.h>
        #ifndef __AVX2__
        #error AVX2 code generation is required
        #endif
        int main(int argc, char**) {
            const __m256i pixels = _mm256_set1_epi32(argc);
            return _mm256_extract_epi32(_mm256_mullo_epi32(pixels, pixels), 0);
        }
    ]=] ANIMATEDWIDGETS_GLASS_CAN_COMPILE_AVX2)
    cmake_pop_check_state()
endif()
if(animatedwidgets_glass_avx2_option AND ANIMATEDWIDGETS_GLASS_CAN_COMPILE_AVX2)
    target_sources(AnimatedWidgetsWidgets PRIVATE
        src/animatedwidgets/glass/internal/gaussianavx2.h
        src/animatedwidgets/glass/internal/gaussianavx2.cpp
    )
    set_source_files_properties(src/animatedwidgets/glass/internal/gaussianavx2.cpp
        PROPERTIES COMPILE_OPTIONS ${animatedwidgets_glass_avx2_option}
    )
    target_compile_definitions(AnimatedWidgetsWidgets PUBLIC ANIMATEDWIDGETS_GLASS_HAS_AVX2)
endif()

set(ANIMATEDWIDGETS_HAS_SMOOTHSCROLLBAR OFF)
if(TARGET SmoothScrollbar::SmoothScrollbar)
    target_link_libraries(AnimatedWidgetsWidgets PRIVATE SmoothScrollbar::SmoothScrollbar)
    target_compile_definitions(AnimatedWidgetsWidgets PRIVATE ANIMATEDWIDGETS_HAS_SMOOTHSCROLLBAR)
    set(ANIMATEDWIDGETS_HAS_SMOOTHSCROLLBAR ON)
    message(STATUS "AnimatedWidgets: SmoothScrollbar enabled")
else()
    message(STATUS "AnimatedWidgets: SmoothScrollbar not found; using native scrolling")
endif()

add_library(AnimatedWidgets INTERFACE)
add_library(AnimatedWidgets::AnimatedWidgets ALIAS AnimatedWidgets)
target_link_libraries(AnimatedWidgets INTERFACE AnimatedWidgetsWidgets)

if(BUILD_DESIGNER_PLUGIN)
    add_subdirectory(plugins/designer)
endif()

if(BUILD_STYLE_EDITOR)
    add_subdirectory(styleeditor)
    add_subdirectory(plugins/styleeditor)
    target_link_libraries(animatedwidgets-styleeditor PRIVATE AnimatedWidgetsPreviewCatalog)
    add_dependencies(animatedwidgets-styleeditor animatedwidgetsstyleeditorplugins)
endif()

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(ANIMATEDWIDGETS_ENABLE_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    install(DIRECTORY include/animatedwidgets/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/animatedwidgets
        FILES_MATCHING PATTERN "*.h")
    install(TARGETS AnimatedWidgetsCore AnimatedWidgetsStyle AnimatedWidgetsStyleEditorApi AnimatedWidgetsWidgets AnimatedWidgets
        EXPORT AnimatedWidgetsTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    if(BUILD_DESIGNER_PLUGIN)
        install(TARGETS animatedwidgetsdesigner
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/qtplugins/designer
            RUNTIME DESTINATION ${CMAKE_INSTALL_LIBDIR}/qtplugins/designer
        )
    endif()
    install(EXPORT AnimatedWidgetsTargets
        FILE AnimatedWidgetsTargets.cmake
        NAMESPACE AnimatedWidgets::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AnimatedWidgets
    )

    configure_package_config_file(
        cmake/AnimatedWidgetsConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/AnimatedWidgetsConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AnimatedWidgets
    )
    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/AnimatedWidgetsConfigVersion.cmake
        COMPATIBILITY SameMajorVersion
    )
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/AnimatedWidgetsConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/AnimatedWidgetsConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AnimatedWidgets
    )
endif()

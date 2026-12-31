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

set(animatedwidgets_core_sources
    include/animatedwidgets/core/animationcontroller.h
    src/animatedwidgets/core/animationcontroller.cpp
    include/animatedwidgets/core/animationspec.h
    include/animatedwidgets/core/valuetransition.h
    src/animatedwidgets/core/valuetransition.cpp
)

add_library(AnimatedWidgetsCore ${animatedwidgets_core_sources})
add_library(AnimatedWidgets::Core ALIAS AnimatedWidgetsCore)
target_include_directories(AnimatedWidgetsCore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(AnimatedWidgetsCore PUBLIC Qt${QT_VERSION_MAJOR}::Core)

set(animatedwidgets_style_sources
    include/animatedwidgets/style/buttonstyles.h
    src/animatedwidgets/style/buttonstyles.cpp
    include/animatedwidgets/style/calendarstyles.h
    src/animatedwidgets/style/calendarstyles.cpp
    include/animatedwidgets/style/labelstyles.h
    include/animatedwidgets/style/progressbarstyles.h
    include/animatedwidgets/style/scrollbarstyles.h
    include/animatedwidgets/style/sliderstyles.h
    include/animatedwidgets/style/switchstyles.h
    include/animatedwidgets/style/colorpalette.h
    src/animatedwidgets/style/colorpalette.cpp
    include/animatedwidgets/style/comboboxstyles.h
    src/animatedwidgets/style/comboboxstyles.cpp
    include/animatedwidgets/style/containerstyles.h
    src/animatedwidgets/style/containerstyles.cpp
    include/animatedwidgets/style/effectschema.h
    src/animatedwidgets/style/effectschema.cpp
    include/animatedwidgets/style/effectspec.h
    src/animatedwidgets/style/effectspec.cpp
    include/animatedwidgets/style/effectstyledata.h
    src/animatedwidgets/style/effectstyledata.cpp
    include/animatedwidgets/style/glasspatch.h
    include/animatedwidgets/style/glassstyle.h
    src/animatedwidgets/style/glassstyle.cpp
    include/animatedwidgets/style/inputstyles.h
    src/animatedwidgets/style/inputstyles.cpp
    include/animatedwidgets/style/patchvalue.h
    include/animatedwidgets/style/popupstyles.h
    src/animatedwidgets/style/popupstyles.cpp
    include/animatedwidgets/style/rendererref.h
    src/animatedwidgets/style/rendererref.cpp
    include/animatedwidgets/style/rendererspec.h
    include/animatedwidgets/style/resolvedstyle.h
    src/animatedwidgets/style/resolvedstyle.cpp
    include/animatedwidgets/style/resolvedstylev2.h
    src/animatedwidgets/style/resolvedstylev2.cpp
    include/animatedwidgets/style/selectionstyles.h
    src/animatedwidgets/style/selectionstyles.cpp
    include/animatedwidgets/style/shadowpatch.h
    include/animatedwidgets/style/shadowstyle.h
    src/animatedwidgets/style/shadowstyle.cpp
    include/animatedwidgets/style/sheenstyle.h
    src/animatedwidgets/style/sheenstyle.cpp
    include/animatedwidgets/style/spotlightstyle.h
    src/animatedwidgets/style/spotlightstyle.cpp
    include/animatedwidgets/style/stateproxy.h
    include/animatedwidgets/style/stylederivation.h
    src/animatedwidgets/style/stylederivation.cpp
    include/animatedwidgets/style/styleprimitives.h
    src/animatedwidgets/style/styleprimitives.cpp
    include/animatedwidgets/style/styleresolver.h
    src/animatedwidgets/style/styleresolver.cpp
    include/animatedwidgets/style/styleresolverv2.h
    src/animatedwidgets/style/styleresolverv2.cpp
    include/animatedwidgets/style/stylerule.h
    src/animatedwidgets/style/stylerule.cpp
    include/animatedwidgets/style/surfacefill.h
    src/animatedwidgets/style/surfacefill.cpp
    include/animatedwidgets/style/surfacefillpainter.h
    src/animatedwidgets/style/surfacefillpainter.cpp
    include/animatedwidgets/style/surfacefilltransition.h
    src/animatedwidgets/style/surfacefilltransition.cpp
    include/animatedwidgets/style/theme.h
    src/animatedwidgets/style/theme.cpp
    include/animatedwidgets/style/themepresets.h
    src/animatedwidgets/style/themepresets.cpp
    include/animatedwidgets/style/themecodec.h
    src/animatedwidgets/style/themecodec.cpp
    include/animatedwidgets/style/themecodeccontext.h
    src/animatedwidgets/style/themecodeccontext.cpp
    include/animatedwidgets/style/themepatch.h
    src/animatedwidgets/style/themepatch.cpp
    include/animatedwidgets/style/themetokens.h
    src/animatedwidgets/style/themetokens.cpp
    include/animatedwidgets/style/widgetstyledata.h
    src/animatedwidgets/style/widgetstyledata.cpp
    include/animatedwidgets/style/widgettheme.h
    src/animatedwidgets/style/widgettheme.cpp

    src/animatedwidgets/style/internal/aurorafillrenderer.cpp
    src/animatedwidgets/style/internal/aurorafillrenderer.h
    src/animatedwidgets/style/internal/imagefillrenderer.cpp
    src/animatedwidgets/style/internal/imagefillrenderer.h
    src/animatedwidgets/style/internal/legacythemeprojection.cpp
    src/animatedwidgets/style/internal/legacythemeprojection.h
    src/animatedwidgets/style/internal/meshfillrenderer.cpp
    src/animatedwidgets/style/internal/meshfillrenderer.h
    src/animatedwidgets/style/internal/resolvedstateplan.h
    src/animatedwidgets/style/internal/stylesnapshotutils.cpp
    src/animatedwidgets/style/internal/stylesnapshotutils.h
    src/animatedwidgets/style/internal/surfacefillcodec.cpp
    src/animatedwidgets/style/internal/surfacefillcodec.h
)

add_library(AnimatedWidgetsStyle ${animatedwidgets_style_sources})
add_library(AnimatedWidgets::Style ALIAS AnimatedWidgetsStyle)
target_include_directories(AnimatedWidgetsStyle PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_include_directories(AnimatedWidgetsStyle PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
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

set(animatedwidgets_common_headers
    include/animatedwidgets/namespacealias.h
)

set(animatedwidgets_buttons_sources
    include/animatedwidgets/buttons/animatedbuttonbase.h
    src/animatedwidgets/buttons/animatedbuttonbase.cpp
    include/animatedwidgets/buttons/borderedbutton.h
    src/animatedwidgets/buttons/borderedbutton.cpp
    include/animatedwidgets/buttons/borderediconbutton.h
    src/animatedwidgets/buttons/borderediconbutton.cpp
    include/animatedwidgets/buttons/buttonlayoutoption.h
    include/animatedwidgets/buttons/buttonpaintcontext.h
    include/animatedwidgets/buttons/buttonpaintoption.h
    include/animatedwidgets/buttons/buttonrenderer.h
    src/animatedwidgets/buttons/buttonrenderer.cpp
    include/animatedwidgets/buttons/buttonstate.h
    include/animatedwidgets/buttons/buttonstatestyle.h
    include/animatedwidgets/buttons/buttonsurfaceoptions.h
    include/animatedwidgets/buttons/checkableiconpainter.h
    src/animatedwidgets/buttons/checkableiconpainter.cpp
    include/animatedwidgets/buttons/checkbox.h
    src/animatedwidgets/buttons/checkbox.cpp
    include/animatedwidgets/buttons/filledbutton.h
    src/animatedwidgets/buttons/filledbutton.cpp
    include/animatedwidgets/buttons/fillediconbutton.h
    src/animatedwidgets/buttons/fillediconbutton.cpp
    include/animatedwidgets/buttons/hoverbutton.h
    src/animatedwidgets/buttons/hoverbutton.cpp
    include/animatedwidgets/buttons/hovericonbutton.h
    src/animatedwidgets/buttons/hovericonbutton.cpp
    include/animatedwidgets/buttons/outlinebutton.h
    src/animatedwidgets/buttons/outlinebutton.cpp
    include/animatedwidgets/buttons/outlineiconbutton.h
    src/animatedwidgets/buttons/outlineiconbutton.cpp
    include/animatedwidgets/buttons/radiobutton.h
    src/animatedwidgets/buttons/radiobutton.cpp
    include/animatedwidgets/buttons/variantbuttons.h

    src/animatedwidgets/buttons/internal/buttonstylepainter.cpp
    src/animatedwidgets/buttons/internal/buttonstylepainter.h
    src/animatedwidgets/buttons/internal/checkableiconanimator.cpp
    src/animatedwidgets/buttons/internal/checkableiconanimator.h
    src/animatedwidgets/buttons/internal/selectionappearance.cpp
    src/animatedwidgets/buttons/internal/selectionappearance.h
)

set(animatedwidgets_calendars_sources
    include/animatedwidgets/calendars/calendardaterangeselectpopup.h
    src/animatedwidgets/calendars/calendardaterangeselectpopup.cpp
    include/animatedwidgets/calendars/calendardateselector.h
    src/animatedwidgets/calendars/calendardateselector.cpp
    include/animatedwidgets/calendars/calendardateselectpopup.h
    src/animatedwidgets/calendars/calendardateselectpopup.cpp
    include/animatedwidgets/calendars/calendardatetimeselectpopup.h
    src/animatedwidgets/calendars/calendardatetimeselectpopup.cpp
    include/animatedwidgets/calendars/calendarmonthselector.h
    src/animatedwidgets/calendars/calendarmonthselector.cpp
    include/animatedwidgets/calendars/calendarmonthselectpopup.h
    src/animatedwidgets/calendars/calendarmonthselectpopup.cpp
    include/animatedwidgets/calendars/calendarappearance.h
    src/animatedwidgets/calendars/calendarappearance.cpp
    include/animatedwidgets/calendars/calendarsectiondata.h
    include/animatedwidgets/calendars/calendartimeselector.h
    src/animatedwidgets/calendars/calendartimeselector.cpp
    include/animatedwidgets/calendars/calendaryearselector.h
    src/animatedwidgets/calendars/calendaryearselector.cpp
    include/animatedwidgets/calendars/calendaryearselectpopup.h
    src/animatedwidgets/calendars/calendaryearselectpopup.cpp

    src/animatedwidgets/calendars/internal/calendardateitemdelegate.cpp
    src/animatedwidgets/calendars/internal/calendardateitemdelegate.h
    src/animatedwidgets/calendars/internal/calendardateutils.cpp
    src/animatedwidgets/calendars/internal/calendardateutils.h
    src/animatedwidgets/calendars/internal/calendarstyleutils.cpp
    src/animatedwidgets/calendars/internal/calendarstyleutils.h
    src/animatedwidgets/calendars/internal/calendarthemebridge.cpp
    src/animatedwidgets/calendars/internal/calendarthemebridge.h
    src/animatedwidgets/calendars/internal/calendartimeitemstyledelegate.cpp
    src/animatedwidgets/calendars/internal/calendartimeitemstyledelegate.h

    src/animatedwidgets/calendars/resources/calendars.qrc
)

set(animatedwidgets_comboboxes_sources
    include/animatedwidgets/comboboxes/cascadercombobox.h
    src/animatedwidgets/comboboxes/cascadercombobox.cpp
    include/animatedwidgets/comboboxes/combobox.h
    src/animatedwidgets/comboboxes/combobox.cpp
    include/animatedwidgets/comboboxes/comboboxlayoutoption.h
    include/animatedwidgets/comboboxes/comboboxpaintcontext.h
    include/animatedwidgets/comboboxes/comboboxpaintoption.h
    include/animatedwidgets/comboboxes/comboboxrenderer.h
    src/animatedwidgets/comboboxes/comboboxrenderer.cpp
    include/animatedwidgets/comboboxes/combolistpopup.h
    src/animatedwidgets/comboboxes/combolistpopup.cpp
    include/animatedwidgets/comboboxes/combopopupmodel.h
    src/animatedwidgets/comboboxes/combopopupmodel.cpp
    include/animatedwidgets/comboboxes/compositecombobox.h
    src/animatedwidgets/comboboxes/compositecombobox.cpp
    include/animatedwidgets/comboboxes/creatablecombobox.h
    src/animatedwidgets/comboboxes/creatablecombobox.cpp
    include/animatedwidgets/comboboxes/hierarchicalcombobox.h
    src/animatedwidgets/comboboxes/hierarchicalcombobox.cpp
    include/animatedwidgets/comboboxes/multiselectcombobox.h
    src/animatedwidgets/comboboxes/multiselectcombobox.cpp
    include/animatedwidgets/comboboxes/searchcombobox.h
    src/animatedwidgets/comboboxes/searchcombobox.cpp
    include/animatedwidgets/comboboxes/treecombobox.h
    src/animatedwidgets/comboboxes/treecombobox.cpp

    src/animatedwidgets/comboboxes/internal/comboboxstylepainter.cpp
    src/animatedwidgets/comboboxes/internal/comboboxstylepainter.h
    src/animatedwidgets/comboboxes/internal/combocreationutils.cpp
    src/animatedwidgets/comboboxes/internal/combocreationutils.h
    src/animatedwidgets/comboboxes/internal/treepopupmodel.cpp
    src/animatedwidgets/comboboxes/internal/treepopupmodel.h

    src/animatedwidgets/comboboxes/resources/comboboxes.qrc
)

set(animatedwidgets_containers_sources
    include/animatedwidgets/containers/cardbox.h
    src/animatedwidgets/containers/cardbox.cpp
)

set(animatedwidgets_effects_sources
    include/animatedwidgets/effects/dropshadoweffect.h
    src/animatedwidgets/effects/dropshadoweffect.cpp
    include/animatedwidgets/effects/sheeneffect.h
    src/animatedwidgets/effects/sheeneffect.cpp
    include/animatedwidgets/effects/spotlighteffect.h
    src/animatedwidgets/effects/spotlighteffect.cpp
    include/animatedwidgets/effects/surfaceeffects.h
    src/animatedwidgets/effects/surfaceeffects.cpp
    include/animatedwidgets/effects/surfacegeometry.h
    include/animatedwidgets/effects/surfacepipeline.h
    src/animatedwidgets/effects/surfacepipeline.cpp
    include/animatedwidgets/effects/visualeffect.h
    src/animatedwidgets/effects/visualeffect.cpp

    src/animatedwidgets/effects/internal/pipelineeffectutils.h
    src/animatedwidgets/effects/internal/pipelineglassutils.h
    src/animatedwidgets/effects/internal/surfaceeffectsbridge.h
)

set(animatedwidgets_glass_sources
    include/animatedwidgets/glass/glasssurface.h
    src/animatedwidgets/glass/glasssurface.cpp

    src/animatedwidgets/glass/internal/backdrop.cpp
    src/animatedwidgets/glass/internal/backdrop.h
    src/animatedwidgets/glass/internal/blurprocessor.cpp
    src/animatedwidgets/glass/internal/blurprocessor.h
)

set(animatedwidgets_inputs_sources
    include/animatedwidgets/inputs/compositedoublespinbox.h
    src/animatedwidgets/inputs/compositedoublespinbox.cpp
    include/animatedwidgets/inputs/compositeinputbase.h
    src/animatedwidgets/inputs/compositeinputbase.cpp
    include/animatedwidgets/inputs/compositelineedit.h
    src/animatedwidgets/inputs/compositelineedit.cpp
    include/animatedwidgets/inputs/compositeplaintextedit.h
    src/animatedwidgets/inputs/compositeplaintextedit.cpp
    include/animatedwidgets/inputs/compositespinbox.h
    src/animatedwidgets/inputs/compositespinbox.cpp
    include/animatedwidgets/inputs/doublespinbox.h
    src/animatedwidgets/inputs/doublespinbox.cpp
    include/animatedwidgets/inputs/iconlineedit.h
    src/animatedwidgets/inputs/iconlineedit.cpp
    include/animatedwidgets/inputs/inputlayoutoption.h
    include/animatedwidgets/inputs/inputpaintcontext.h
    include/animatedwidgets/inputs/inputpaintoption.h
    include/animatedwidgets/inputs/inputrenderer.h
    src/animatedwidgets/inputs/inputrenderer.cpp
    include/animatedwidgets/inputs/inputstate.h
    include/animatedwidgets/inputs/lineedit.h
    src/animatedwidgets/inputs/lineedit.cpp
    include/animatedwidgets/inputs/passwordlineedit.h
    src/animatedwidgets/inputs/passwordlineedit.cpp
    include/animatedwidgets/inputs/plaintextedit.h
    src/animatedwidgets/inputs/plaintextedit.cpp
    include/animatedwidgets/inputs/searchlineedit.h
    src/animatedwidgets/inputs/searchlineedit.cpp
    include/animatedwidgets/inputs/spinbox.h
    src/animatedwidgets/inputs/spinbox.cpp
    include/animatedwidgets/inputs/textbrowser.h
    src/animatedwidgets/inputs/textbrowser.cpp
    include/animatedwidgets/inputs/textedit.h
    src/animatedwidgets/inputs/textedit.cpp

    src/animatedwidgets/inputs/internal/inputpalettesync.cpp
    src/animatedwidgets/inputs/internal/inputpalettesync.h
    src/animatedwidgets/inputs/internal/inputstylepainter.cpp
    src/animatedwidgets/inputs/internal/inputstylepainter.h
    src/animatedwidgets/inputs/internal/inputthemesync.cpp
    src/animatedwidgets/inputs/internal/inputthemesync.h
    src/animatedwidgets/inputs/internal/multilineinputappearance.cpp
    src/animatedwidgets/inputs/internal/multilineinputappearance.h
    src/animatedwidgets/inputs/internal/spinboxappearance.cpp
    src/animatedwidgets/inputs/internal/spinboxappearance.h

    src/animatedwidgets/inputs/resources/inputs.qrc
)

set(animatedwidgets_labels_sources
    include/animatedwidgets/labels/clickableiconlabel.h
    src/animatedwidgets/labels/clickableiconlabel.cpp
    include/animatedwidgets/labels/iconlabel.h
    src/animatedwidgets/labels/iconlabel.cpp
    include/animatedwidgets/labels/labelbase.h
    src/animatedwidgets/labels/labelbase.cpp
    include/animatedwidgets/labels/marqueelabel.h
    src/animatedwidgets/labels/marqueelabel.cpp
    include/animatedwidgets/labels/multilinelabel.h
    src/animatedwidgets/labels/multilinelabel.cpp
    include/animatedwidgets/labels/taglayoutoption.h
    include/animatedwidgets/labels/tagpaintcontext.h
    include/animatedwidgets/labels/tagpaintoption.h
    include/animatedwidgets/labels/tagrenderer.h
    src/animatedwidgets/labels/tagrenderer.cpp
    include/animatedwidgets/labels/tagappearance.h
    include/animatedwidgets/labels/tagwidget.h
    src/animatedwidgets/labels/tagwidget.cpp

    src/animatedwidgets/labels/internal/iconlabelcontent.h
    src/animatedwidgets/labels/internal/labellayoututils.h
    src/animatedwidgets/labels/internal/tagstylepainter.cpp
    src/animatedwidgets/labels/internal/tagstylepainter.h
)

set(animatedwidgets_popups_sources
    include/animatedwidgets/popups/basepopupdlg.h
    src/animatedwidgets/popups/basepopupdlg.cpp
    include/animatedwidgets/popups/cascadercolumnview.h
    src/animatedwidgets/popups/cascadercolumnview.cpp
    include/animatedwidgets/popups/cascaderpopupmenu.h
    src/animatedwidgets/popups/cascaderpopupmenu.cpp
    include/animatedwidgets/popups/defaultpopupmenuliststyle.h
    src/animatedwidgets/popups/defaultpopupmenuliststyle.cpp
    include/animatedwidgets/popups/defaultpopupmenumodel.h
    src/animatedwidgets/popups/defaultpopupmenumodel.cpp
    include/animatedwidgets/popups/defaultpopupmenustyle.h
    src/animatedwidgets/popups/defaultpopupmenustyle.cpp
    include/animatedwidgets/popups/fadeslidepopupanimation.h
    src/animatedwidgets/popups/fadeslidepopupanimation.cpp
    include/animatedwidgets/popups/groupedpopupmenumodel.h
    src/animatedwidgets/popups/groupedpopupmenumodel.cpp
    include/animatedwidgets/popups/popupanimation.h
    src/animatedwidgets/popups/popupanimation.cpp
    include/animatedwidgets/popups/popupmenu.h
    src/animatedwidgets/popups/popupmenu.cpp
    include/animatedwidgets/popups/popupmenufiltermodel.h
    src/animatedwidgets/popups/popupmenufiltermodel.cpp
    include/animatedwidgets/popups/popupmenugroup.h
    include/animatedwidgets/popups/popupmenuitem.h
    include/animatedwidgets/popups/popupmenuitemdelegate.h
    src/animatedwidgets/popups/popupmenuitemdelegate.cpp
    include/animatedwidgets/popups/popupmenuliststyle.h
    include/animatedwidgets/popups/popupmenunode.h
    src/animatedwidgets/popups/popupmenunode.cpp
    include/animatedwidgets/popups/ipopupmenustyle.h
    include/animatedwidgets/popups/popupmenurowtype.h
    include/animatedwidgets/popups/searchpopupmenu.h
    src/animatedwidgets/popups/searchpopupmenu.cpp
    include/animatedwidgets/popups/treepopupmenu.h
    src/animatedwidgets/popups/treepopupmenu.cpp

    src/animatedwidgets/popups/internal/cascaderitemdelegate.cpp
    src/animatedwidgets/popups/internal/cascaderitemdelegate.h
    src/animatedwidgets/popups/internal/popupdismissfilter.cpp
    src/animatedwidgets/popups/internal/popupdismissfilter.h
    src/animatedwidgets/popups/internal/popupmenuitemdata.cpp
    src/animatedwidgets/popups/internal/popupmenuitemdata.h
    src/animatedwidgets/popups/internal/popupmenuitemlayout.cpp
    src/animatedwidgets/popups/internal/popupmenuitemlayout.h
    src/animatedwidgets/popups/internal/popupmenuresources.h
    src/animatedwidgets/popups/internal/popupmenusizing.cpp
    src/animatedwidgets/popups/internal/popupmenusizing.h
    src/animatedwidgets/popups/internal/popupmenuviewportclip.cpp
    src/animatedwidgets/popups/internal/popupmenuviewportclip.h

    src/animatedwidgets/popups/resources/popups.qrc
)

set(animatedwidgets_progressbars_sources
    include/animatedwidgets/progressbars/progressbar.h
    src/animatedwidgets/progressbars/progressbar.cpp
    include/animatedwidgets/progressbars/progressbar2.h
    src/animatedwidgets/progressbars/progressbar2.cpp
    include/animatedwidgets/progressbars/progressbarlayoutoption.h
    include/animatedwidgets/progressbars/progressbarpaintcontext.h
    include/animatedwidgets/progressbars/progressbarpaintoption.h
    include/animatedwidgets/progressbars/progressbarrenderer.h
    src/animatedwidgets/progressbars/progressbarrenderer.cpp
    include/animatedwidgets/progressbars/progressbarappearance.h

    src/animatedwidgets/progressbars/internal/progressbarstylepainter.cpp
    src/animatedwidgets/progressbars/internal/progressbarstylepainter.h
)

set(animatedwidgets_scrollbars_sources
    include/animatedwidgets/scrollbars/overlayscrollbar.h
    src/animatedwidgets/scrollbars/overlayscrollbar.cpp
    include/animatedwidgets/scrollbars/scrollbar.h
    src/animatedwidgets/scrollbars/scrollbar.cpp
    include/animatedwidgets/scrollbars/scrollbarlayoutoption.h
    include/animatedwidgets/scrollbars/scrollbarpaintcontext.h
    include/animatedwidgets/scrollbars/scrollbarpaintoption.h
    include/animatedwidgets/scrollbars/scrollbarrenderer.h
    src/animatedwidgets/scrollbars/scrollbarrenderer.cpp
    include/animatedwidgets/scrollbars/scrollbarappearance.h

    src/animatedwidgets/scrollbars/internal/scrollbarhandleanimation.cpp
    src/animatedwidgets/scrollbars/internal/scrollbarhandleanimation.h
    src/animatedwidgets/scrollbars/internal/scrollbarstylepainter.cpp
    src/animatedwidgets/scrollbars/internal/scrollbarstylepainter.h
)

set(animatedwidgets_shadow_sources
    include/animatedwidgets/shadow/shadowsurfacelayoutoption.h
    include/animatedwidgets/shadow/shadowsurfacepaintcontext.h
    include/animatedwidgets/shadow/shadowsurfacepaintoption.h
    include/animatedwidgets/shadow/shadowsurfacerenderer.h
    src/animatedwidgets/shadow/shadowsurfacerenderer.cpp
    include/animatedwidgets/shadow/shadowwidget.h
    src/animatedwidgets/shadow/shadowwidget.cpp

    src/animatedwidgets/shadow/internal/shadowsurfacestylepainter.cpp
    src/animatedwidgets/shadow/internal/shadowsurfacestylepainter.h
)

set(animatedwidgets_sliders_sources
    include/animatedwidgets/sliders/rangeslider.h
    src/animatedwidgets/sliders/rangeslider.cpp
    include/animatedwidgets/sliders/slider.h
    src/animatedwidgets/sliders/slider.cpp
    include/animatedwidgets/sliders/slider2.h
    src/animatedwidgets/sliders/slider2.cpp
    include/animatedwidgets/sliders/sliderlayoutoption.h
    include/animatedwidgets/sliders/sliderpaintcontext.h
    include/animatedwidgets/sliders/sliderpaintoption.h
    include/animatedwidgets/sliders/sliderrenderer.h
    src/animatedwidgets/sliders/sliderrenderer.cpp
    include/animatedwidgets/sliders/sliderappearance.h

    src/animatedwidgets/sliders/internal/slidermath.cpp
    src/animatedwidgets/sliders/internal/slidermath.h
    src/animatedwidgets/sliders/internal/sliderpainter.cpp
    src/animatedwidgets/sliders/internal/sliderpainter.h
    src/animatedwidgets/sliders/internal/sliderstylepainter.cpp
    src/animatedwidgets/sliders/internal/sliderstylepainter.h
    src/animatedwidgets/sliders/internal/sliderthemesync.cpp
    src/animatedwidgets/sliders/internal/sliderthemesync.h
    src/animatedwidgets/sliders/internal/slidertooltip.cpp
    src/animatedwidgets/sliders/internal/slidertooltip.h
)

set(animatedwidgets_switches_sources
    include/animatedwidgets/switches/switch.h
    src/animatedwidgets/switches/switch.cpp
    include/animatedwidgets/switches/switchlayoutoption.h
    include/animatedwidgets/switches/switchpaintcontext.h
    include/animatedwidgets/switches/switchpaintoption.h
    include/animatedwidgets/switches/switchrenderer.h
    src/animatedwidgets/switches/switchrenderer.cpp

    src/animatedwidgets/switches/internal/switchstylepainter.cpp
    src/animatedwidgets/switches/internal/switchstylepainter.h
)

set(animatedwidgets_theme_sources
    include/animatedwidgets/theme/effectregistry.h
    src/animatedwidgets/theme/effectregistry.cpp
    include/animatedwidgets/theme/nativestylesheetpolicy.h
    include/animatedwidgets/theme/rendererregistry.h
    src/animatedwidgets/theme/rendererregistry.cpp
    include/animatedwidgets/theme/themebinding.h
    src/animatedwidgets/theme/themebinding.cpp
    include/animatedwidgets/theme/customstyles.h
    src/animatedwidgets/theme/internal/widgetpropertybinding.h
    src/animatedwidgets/theme/internal/widgetpropertybinding.cpp
    include/animatedwidgets/theme/themecontext.h
    src/animatedwidgets/theme/themecontext.cpp
    include/animatedwidgets/theme/thememanager.h
    src/animatedwidgets/theme/thememanager.cpp
    include/animatedwidgets/theme/themescope.h
    src/animatedwidgets/theme/themescope.cpp

    src/animatedwidgets/theme/internal/nativestylesheetcontroller.h
    src/animatedwidgets/theme/internal/nativestylesheetcontroller.cpp
    src/animatedwidgets/theme/internal/pipelineeffectsync.h
    src/animatedwidgets/theme/internal/pipelineeffectsync.cpp
)

set(animatedwidgets_utils_sources
    src/animatedwidgets/utils/checkablelayout.cpp
    src/animatedwidgets/utils/checkablelayout.h
    include/animatedwidgets/utils/buttonstatecolors.h
    src/animatedwidgets/utils/buttonstatecolors.cpp
    include/animatedwidgets/utils/colortransitionutils.h
    src/animatedwidgets/utils/colortransitionutils.cpp
    include/animatedwidgets/utils/iconpainter.h
    src/animatedwidgets/utils/iconpainter.cpp
    include/animatedwidgets/utils/icontextgeometry.h
    src/animatedwidgets/utils/icontextlayout.cpp
    src/animatedwidgets/utils/icontextlayout.h
    include/animatedwidgets/utils/icontextoptions.h
    src/animatedwidgets/utils/icontextpainter.cpp
    src/animatedwidgets/utils/icontextpainter.h
    include/animatedwidgets/utils/iconspin.h
    src/animatedwidgets/utils/iconspin.cpp
    src/animatedwidgets/utils/imageblurutils.cpp
    src/animatedwidgets/utils/imageblurutils.h
    src/animatedwidgets/utils/inputcontextmenu.cpp
    src/animatedwidgets/utils/inputcontextmenu.h
    src/animatedwidgets/utils/inputsurfacefillstate.cpp
    src/animatedwidgets/utils/inputsurfacefillstate.h
    include/animatedwidgets/utils/paintutils.h
    include/animatedwidgets/utils/smoothscrolling.h
    src/animatedwidgets/utils/smoothscrolling.cpp
    src/animatedwidgets/utils/textsearchutils.cpp
    src/animatedwidgets/utils/textsearchutils.h
    src/animatedwidgets/utils/treemodelutils.cpp
    src/animatedwidgets/utils/treemodelutils.h
    include/animatedwidgets/utils/widgetmarginutils.h
    src/animatedwidgets/utils/widgetresources.h
)

add_library(AnimatedWidgetsWidgets
    ${animatedwidgets_common_headers}
    ${animatedwidgets_buttons_sources}
    ${animatedwidgets_calendars_sources}
    ${animatedwidgets_comboboxes_sources}
    ${animatedwidgets_containers_sources}
    ${animatedwidgets_effects_sources}
    ${animatedwidgets_glass_sources}
    ${animatedwidgets_inputs_sources}
    ${animatedwidgets_labels_sources}
    ${animatedwidgets_popups_sources}
    ${animatedwidgets_progressbars_sources}
    ${animatedwidgets_scrollbars_sources}
    ${animatedwidgets_shadow_sources}
    ${animatedwidgets_sliders_sources}
    ${animatedwidgets_switches_sources}
    ${animatedwidgets_theme_sources}
    ${animatedwidgets_utils_sources}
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
    target_compile_definitions(AnimatedWidgetsWidgets PRIVATE ANIMATEDWIDGETS_GLASS_HAS_AVX2)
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

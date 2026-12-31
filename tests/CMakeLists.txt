find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

add_executable(tstcalendardateutils tstcalendardateutils.cpp)
target_link_libraries(tstcalendardateutils PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstcalendardateutils PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstcalendardateutils COMMAND tstcalendardateutils)

add_executable(tstanimationcontroller tstanimationcontroller.cpp)
target_link_libraries(tstanimationcontroller PRIVATE AnimatedWidgets::Core Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstanimationcontroller COMMAND tstanimationcontroller)

add_executable(tstvaluetransition tstvaluetransition.cpp)
target_link_libraries(tstvaluetransition PRIVATE AnimatedWidgets::Core Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstvaluetransition COMMAND tstvaluetransition)

add_executable(tstthemeresolver tstthemeresolver.cpp)
target_link_libraries(tstthemeresolver PRIVATE AnimatedWidgets::Style Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstthemeresolver PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstthemeresolver COMMAND tstthemeresolver)

add_executable(tstthemecodec tstthemecodec.cpp themecodec.qrc)
target_link_libraries(tstthemecodec PRIVATE AnimatedWidgets::Style Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstthemecodec COMMAND tstthemecodec)

add_executable(tstthememanager tstthememanager.cpp)
target_link_libraries(tstthememanager PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstthememanager COMMAND tstthememanager)

add_executable(tstsliders tstsliders.cpp)
target_link_libraries(tstsliders PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstsliders PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstsliders COMMAND tstsliders)

add_executable(tstprogressbars tstprogressbars.cpp)
target_link_libraries(tstprogressbars PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstprogressbars PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstprogressbars COMMAND tstprogressbars)

add_executable(tstglass tstglass.cpp)
target_link_libraries(tstglass PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstglass PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstglass COMMAND tstglass)

add_executable(tstsurfacefill tstsurfacefill.cpp)
target_link_libraries(tstsurfacefill PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstsurfacefill PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstsurfacefill COMMAND tstsurfacefill)

add_executable(tstbuttonstatecolors tstbuttonstatecolors.cpp)
target_link_libraries(tstbuttonstatecolors PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstbuttonstatecolors PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstbuttonstatecolors COMMAND tstbuttonstatecolors)

add_executable(tstbuttontheme tstbuttontheme.cpp)
target_link_libraries(tstbuttontheme PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstbuttontheme COMMAND tstbuttontheme)

add_executable(tsteffecttheme tsteffecttheme.cpp)
target_link_libraries(tsteffecttheme PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tsteffecttheme COMMAND tsteffecttheme)

add_executable(tststage4theme tststage4theme.cpp)
target_link_libraries(tststage4theme PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tststage4theme COMMAND tststage4theme)

if(BUILD_STYLE_EDITOR)
    add_library(tststage5plugin MODULE
        tststage5plugin.h
        tststage5plugin.cpp
    )
    target_link_libraries(tststage5plugin PRIVATE
        AnimatedWidgets::StyleEditorApi
        AnimatedWidgets::Widgets
    )
    if(MSVC)
        target_link_options(tststage5plugin PRIVATE /INCREMENTAL:NO)
    endif()

    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Network)

    add_executable(tststage5theme
        tststage5theme.cpp
        ../styleeditor/plugins/stylepluginregistry.h
        ../styleeditor/plugins/stylepluginregistry.cpp
        ../styleeditor/preview/stylepreviewcanvas.h
        ../styleeditor/preview/stylepreviewcanvas.cpp
        ../styleeditor/preview/stylepreviewchannel.h
        ../styleeditor/preview/stylepreviewchannel.cpp
        ../styleeditor/preview/stylepreviewprotocol.h
        ../styleeditor/preview/stylepreviewprotocol.cpp
        ../styleeditor/preview/stylepreviewworker.h
        ../styleeditor/preview/stylepreviewworker.cpp
        ../styleeditor/utils/stylecodegenerator.h
        ../styleeditor/utils/stylecodegenerator.cpp
        ../styleeditor/utils/styledocumentcodec.h
        ../styleeditor/utils/styledocumentcodec.cpp
        ../styleeditor/utils/stylepreviewutils.h
        ../styleeditor/utils/stylepreviewutils.cpp
        ../styleeditor/utils/styleresourceutils.h
        ../styleeditor/utils/styleresourceutils.cpp
        ../styleeditor/utils/stylewidgettypeutils.h
        ../styleeditor/utils/stylewidgettypeutils.cpp
    )
    target_link_libraries(tststage5theme PRIVATE
        AnimatedWidgets::StyleEditorApi
        AnimatedWidgets::Widgets
        AnimatedWidgetsPreviewCatalog
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Test
    )
    target_compile_definitions(tststage5theme PRIVATE
        STAGE5_TEST_PLUGIN_PATH="$<TARGET_FILE:tststage5plugin>"
        STYLE_PLUGIN_DIRECTORY="$<TARGET_FILE_DIR:animatedwidgets-styleeditor>/plugins/styleeditor"
    )
    add_dependencies(tststage5theme tststage5plugin animatedwidgetsstyleeditorplugins)
    add_test(NAME tststage5theme COMMAND tststage5theme)
endif()

add_executable(tsticonproperties tsticonproperties.cpp)
target_link_libraries(tsticonproperties PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tsticonproperties PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tsticonproperties COMMAND tsticonproperties)

add_executable(tstdefaultpopupmenumodel tstdefaultpopupmenumodel.cpp)
target_link_libraries(tstdefaultpopupmenumodel PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstdefaultpopupmenumodel COMMAND tstdefaultpopupmenumodel)

add_executable(tstgroupedpopupmenumodel tstgroupedpopupmenumodel.cpp)
target_link_libraries(tstgroupedpopupmenumodel PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tstgroupedpopupmenumodel COMMAND tstgroupedpopupmenumodel)

add_executable(tstcombopopupmodel tstcombopopupmodel.cpp)
target_link_libraries(tstcombopopupmodel PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstcombopopupmodel PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstcombopopupmodel COMMAND tstcombopopupmodel)

add_executable(tstcombocreationutils tstcombocreationutils.cpp)
target_link_libraries(tstcombocreationutils PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstcombocreationutils PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstcombocreationutils COMMAND tstcombocreationutils)

add_executable(tsttreepathutils tsttreepathutils.cpp)
target_link_libraries(tsttreepathutils PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tsttreepathutils PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tsttreepathutils COMMAND tsttreepathutils)

add_executable(tstpopupmenufiltermodel tstpopupmenufiltermodel.cpp)
target_link_libraries(tstpopupmenufiltermodel PRIVATE AnimatedWidgets::Widgets Qt${QT_VERSION_MAJOR}::Test)
target_include_directories(tstpopupmenufiltermodel PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME tstpopupmenufiltermodel COMMAND tstpopupmenufiltermodel)

if(BUILD_STYLE_EDITOR)
    add_executable(tststylepluginregistry
        tststylepluginregistry.cpp
        ../styleeditor/plugins/stylepluginregistry.cpp
        ../styleeditor/utils/stylewidgettypeutils.cpp
    )
    target_link_libraries(tststylepluginregistry PRIVATE AnimatedWidgets::StyleEditorApi AnimatedWidgetsPreviewCatalog Qt${QT_VERSION_MAJOR}::Test)
    target_compile_definitions(tststylepluginregistry PRIVATE
        STYLE_PLUGIN_DIRECTORY="$<TARGET_FILE_DIR:animatedwidgets-styleeditor>/plugins/styleeditor"
    )
    add_dependencies(tststylepluginregistry animatedwidgetsstyleeditorplugins)
    add_test(NAME tststylepluginregistry COMMAND tststylepluginregistry)

    add_executable(tstscreencolorutils
        tstscreencolorutils.cpp
        ../styleeditor/utils/screencolorutils.h
        ../styleeditor/utils/screencolorutils.cpp
    )
    target_link_libraries(tstscreencolorutils PRIVATE Qt${QT_VERSION_MAJOR}::Gui Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tstscreencolorutils COMMAND tstscreencolorutils)

    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Network)

    add_executable(tststylepreviewprotocol
        tststylepreviewprotocol.cpp
        ../styleeditor/preview/stylepreviewprotocol.h
        ../styleeditor/preview/stylepreviewprotocol.cpp
        ../styleeditor/preview/stylepreviewchannel.h
        ../styleeditor/preview/stylepreviewchannel.cpp
        ../styleeditor/document/styleeditorsession.h
        ../styleeditor/document/styleeditorsession.cpp
        ../styleeditor/plugins/stylepluginregistry.h
        ../styleeditor/plugins/stylepluginregistry.cpp
        ../styleeditor/utils/styledocumentcodec.cpp
        ../styleeditor/utils/styleresourceutils.cpp
        ../styleeditor/utils/stylewidgettypeutils.cpp
    )
    target_link_libraries(tststylepreviewprotocol PRIVATE AnimatedWidgets::StyleEditorApi AnimatedWidgets::Style Qt${QT_VERSION_MAJOR}::Network Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststylepreviewprotocol COMMAND tststylepreviewprotocol)

    add_executable(tststylethemeutils
        tststylethemeutils.cpp
        ../styleeditor/utils/stylethemeutils.h
        ../styleeditor/utils/stylethemeutils.cpp
        ../styleeditor/resources/stylethemes.qrc
    )
    target_link_libraries(tststylethemeutils PRIVATE Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststylethemeutils COMMAND tststylethemeutils)

    add_executable(tststyleicontreemodel
        tststyleicontreemodel.cpp
        ../styleeditor/panels/styleicontreemodel.h
        ../styleeditor/panels/styleicontreemodel.cpp
    )
    target_link_libraries(tststyleicontreemodel PRIVATE Qt${QT_VERSION_MAJOR}::Gui Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststyleicontreemodel COMMAND tststyleicontreemodel)

    add_executable(tststyleresourceutils
        tststyleresourceutils.cpp
        ../styleeditor/utils/styleresourceutils.cpp
        ../styleeditor/utils/stylecodegenerator.cpp
        ../styleeditor/utils/styledocumentcodec.cpp
        ../styleeditor/document/styledocumentsession.cpp
    )
    target_link_libraries(tststyleresourceutils PRIVATE AnimatedWidgets::StyleEditorApi AnimatedWidgets::Style Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststyleresourceutils COMMAND tststyleresourceutils)

    add_executable(tststylepropertybuilder
        tststylepropertybuilder.cpp
        stylepropertytestobject.h
        ../styleeditor/utils/stylecodegenerator.h
        ../styleeditor/utils/stylecodegenerator.cpp
        ../styleeditor/utils/styleresourceutils.cpp
        ../styleeditor/utils/styledocumentcodec.h
        ../styleeditor/utils/styledocumentcodec.cpp
    )
    target_link_libraries(tststylepropertybuilder PRIVATE AnimatedWidgets::StyleEditorApi AnimatedWidgets::Style Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststylepropertybuilder COMMAND tststylepropertybuilder)

    add_executable(tststyledocumentsession
        tststyledocumentsession.cpp
        ../styleeditor/document/styledocumentsession.h
        ../styleeditor/document/styledocumentsession.cpp
        ../styleeditor/utils/stylepreviewutils.h
        ../styleeditor/utils/stylepreviewutils.cpp
        ../styleeditor/utils/styledocumentcodec.h
        ../styleeditor/utils/styledocumentcodec.cpp
        ../styleeditor/utils/stylecodegenerator.h
        ../styleeditor/utils/stylecodegenerator.cpp
        ../styleeditor/utils/styleresourceutils.cpp
    )
    target_link_libraries(tststyledocumentsession PRIVATE AnimatedWidgets::StyleEditorApi AnimatedWidgets::Style Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststyledocumentsession COMMAND tststyledocumentsession)

    add_executable(tststylewidgettreemodel
        tststylewidgettreemodel.cpp
        ../styleeditor/panels/stylewidgettreemodel.h
        ../styleeditor/panels/stylewidgettreemodel.cpp
        ../styleeditor/utils/stylewidgettypeutils.h
        ../styleeditor/utils/stylewidgettypeutils.cpp
    )
    target_link_libraries(tststylewidgettreemodel PRIVATE AnimatedWidgets::StyleEditorApi Qt${QT_VERSION_MAJOR}::Test)
    add_test(NAME tststylewidgettreemodel COMMAND tststylewidgettreemodel)
endif()

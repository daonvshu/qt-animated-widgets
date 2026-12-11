add_custom_target(animatedwidgetsstyleeditorplugins)

set(style_preview_catalog_dir "${PROJECT_SOURCE_DIR}/styleeditor/preview")
set(style_plugin_shared_sources
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylepluginproperties.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylepluginproperties.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/styleplugintypeutils.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/styleobjectproperties.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/popupstylebindings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/progressbarstylebindings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/scrollbarstylebindings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/sliderstylebindings.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylepreviewdata.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylepreviewdata.cpp
)

add_library(AnimatedWidgetsPreviewCatalog STATIC
    ${style_preview_catalog_dir}/stylepreviewcatalog.h
    ${style_preview_catalog_dir}/stylepreviewcatalog.cpp
    ${style_plugin_shared_sources}
)
target_link_libraries(AnimatedWidgetsPreviewCatalog PRIVATE
    AnimatedWidgets::StyleEditorApi
    AnimatedWidgets::AnimatedWidgets
)

function(animatedwidgets_add_style_plugin category)
    set(target "animatedwidgetsstyleeditor${category}")
    set(sources ${ARGN})
    list(TRANSFORM sources PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")
    add_library(${target} MODULE ${sources} ${style_plugin_shared_sources})
    target_compile_definitions(${target} PRIVATE ANIMATEDWIDGETS_STYLE_PLUGIN_MODULE)
    target_sources(AnimatedWidgetsPreviewCatalog PRIVATE ${sources})
    target_link_libraries(${target} PRIVATE
        AnimatedWidgets::StyleEditorApi
        AnimatedWidgets::AnimatedWidgets
    )
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME "animatedwidgets-styleeditor-${category}"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/styleeditor/plugins/styleeditor"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/styleeditor/plugins/styleeditor"
    )
    add_dependencies(animatedwidgetsstyleeditorplugins ${target})
endfunction()

add_subdirectory(buttons)
add_subdirectory(labels)
add_subdirectory(selections)
add_subdirectory(switches)
add_subdirectory(progressbars)
add_subdirectory(sliders)
add_subdirectory(scrollbars)
add_subdirectory(inputs)
add_subdirectory(comboboxes)
add_subdirectory(tags)
add_subdirectory(calendars)
add_subdirectory(popups)
add_subdirectory(containers)

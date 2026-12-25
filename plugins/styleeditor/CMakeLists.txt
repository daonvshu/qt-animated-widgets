add_custom_target(animatedwidgetsstyleeditorplugins)

set(style_plugin_output_dir "${CMAKE_BINARY_DIR}/styleeditor/plugins/styleeditor")

# The registry scans the output directory, so remove the retired module from existing builds.
set(retired_tags_plugin "${CMAKE_SHARED_MODULE_PREFIX}animatedwidgets-styleeditor-tags${CMAKE_SHARED_MODULE_SUFFIX}")
file(REMOVE "${style_plugin_output_dir}/${retired_tags_plugin}")
foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES)
    file(REMOVE "${style_plugin_output_dir}/${config}/${retired_tags_plugin}")
endforeach()

set(style_preview_catalog_dir "${PROJECT_SOURCE_DIR}/styleeditor/preview")
set(style_plugin_shared_sources
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylepluginproperties.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylepluginproperties.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/styleplugintypeutils.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/styleobjectproperties.h
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/stylewidgetbindings.h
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
if(MSVC)
    target_compile_options(AnimatedWidgetsPreviewCatalog PRIVATE /bigobj)
endif()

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
    if(MSVC)
        target_compile_options(${target} PRIVATE /bigobj)
        # Avoid MSVC incremental-link thunk/init corruption on statically-linked Qt plugin modules.
        target_link_options(${target} PRIVATE /INCREMENTAL:NO)
    endif()
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME "animatedwidgets-styleeditor-${category}"
        LIBRARY_OUTPUT_DIRECTORY "${style_plugin_output_dir}"
        RUNTIME_OUTPUT_DIRECTORY "${style_plugin_output_dir}"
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
add_subdirectory(calendars)
add_subdirectory(popups)
add_subdirectory(containers)

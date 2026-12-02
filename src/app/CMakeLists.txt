qt_standard_project_setup()

set_source_files_properties(
    resources/app_resources.qrc
    PROPERTIES
        AUTORCC_OPTIONS "-name;app_resources"
)

qt_add_executable(utsure_encoder_app WIN32
    app_settings.cpp
    app_settings.hpp
    batch_import_planner.cpp
    batch_import_planner.hpp
    crash_dump_writer.cpp
    crash_dump_writer.hpp
    encode_job_duplicate.cpp
    encode_job_duplicate.hpp
    encode_job_runner_controller.cpp
    encode_job_runner_controller.hpp
    encode_job_runner_worker.cpp
    encode_job_runner_worker.hpp
    forced_queue_notification.cpp
    forced_queue_notification.hpp
    main.cpp
    main_window.cpp
    main_window.hpp
    preview_audio_controller.cpp
    preview_audio_controller.hpp
    preview_audio_worker.cpp
    preview_audio_worker.hpp
    preview_frame_renderer_controller.cpp
    preview_frame_renderer_controller.hpp
    preview_frame_renderer_worker.cpp
    preview_frame_renderer_worker.hpp
    preview_surface_widget.cpp
    preview_surface_widget.hpp
    queue_terminal_notification.cpp
    queue_terminal_notification.hpp
    resources/app_resources.qrc
    startup_profile.cpp
    startup_profile.hpp
    trim_timeline_widget.cpp
    trim_timeline_widget.hpp
    ui_font.cpp
    ui_font.hpp
    windows_taskbar_progress.cpp
    windows_taskbar_progress.hpp
)

set_target_properties(utsure_encoder_app PROPERTIES AUTORCC ON)

if(WIN32 AND UTSURE_REQUIRE_STATIC_QT)
    qt_import_plugins(utsure_encoder_app INCLUDE Qt6::QWindowsIntegrationPlugin Qt6::QOffscreenIntegrationPlugin)
endif()

target_link_libraries(utsure_encoder_app
    PRIVATE
        Qt6::Multimedia
        Qt6::Widgets
        utsure::encoder_core
)

add_executable(utsure_svg_to_ico EXCLUDE_FROM_ALL tools/svg_to_ico.cpp)
target_link_libraries(utsure_svg_to_ico PRIVATE Qt6::Gui Qt6::Svg)
target_compile_features(utsure_svg_to_ico PRIVATE cxx_std_20)
utsure_enable_warnings(utsure_svg_to_ico)

set(icon_output_dir "${CMAKE_CURRENT_BINARY_DIR}/raster-icons")
set(raster_icons "")
foreach(icon IN ITEMS add remove settings info icon logo play stop browse frame-back frame-forward pause
                      set-in set-out jump-in jump-out chevron-up chevron-down)
    set(source_icon "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/${icon}.svg")
    set(raster_icon "${icon_output_dir}/${icon}.png")
    set(icon_size 64)
    if(icon STREQUAL "icon")
        set(icon_size 256)
    elseif(icon STREQUAL "logo" OR icon STREQUAL "add")
        set(icon_size 128)
    endif()
    add_custom_command(
        OUTPUT "${raster_icon}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${icon_output_dir}"
        COMMAND $<TARGET_FILE:utsure_svg_to_ico> --png "${icon_size}" "${source_icon}" "${raster_icon}"
        DEPENDS utsure_svg_to_ico "${source_icon}"
        VERBATIM
    )
    list(APPEND raster_icons "${raster_icon}")
endforeach()
qt_add_resources(utsure_encoder_app "app_icons"
    PREFIX "/icons" BASE "${icon_output_dir}" FILES ${raster_icons}
)

if(WIN32)

    set(utsure_windows_icon_svg "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/icon.svg")
    set(utsure_windows_icon_ico "${CMAKE_CURRENT_BINARY_DIR}/resources/utsure.ico")

    add_custom_command(
        OUTPUT "${utsure_windows_icon_ico}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/resources"
        COMMAND $<TARGET_FILE:utsure_svg_to_ico> "${utsure_windows_icon_svg}" "${utsure_windows_icon_ico}"
        DEPENDS
            utsure_svg_to_ico
            "${utsure_windows_icon_svg}"
        VERBATIM
    )

    set(UTSURE_WINDOWS_APP_ICON_PATH "${utsure_windows_icon_ico}")
    configure_file(
        resources/windows_app_icon.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/windows_app_icon.rc"
        @ONLY
    )

    add_custom_target(utsure_windows_shell_icon DEPENDS "${utsure_windows_icon_ico}")
    add_dependencies(utsure_encoder_app utsure_windows_shell_icon)
    target_sources(utsure_encoder_app PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/windows_app_icon.rc")
    set_source_files_properties(
        "${CMAKE_CURRENT_BINARY_DIR}/windows_app_icon.rc"
        PROPERTIES
            OBJECT_DEPENDS "${utsure_windows_icon_ico}"
    )

    target_link_libraries(utsure_encoder_app PRIVATE dbghelp dwmapi ole32 psapi)
endif()

target_compile_features(utsure_encoder_app PRIVATE cxx_std_20)

set_target_properties(utsure_encoder_app PROPERTIES OUTPUT_NAME "utsure")

utsure_enable_warnings(utsure_encoder_app)

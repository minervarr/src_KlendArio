# ---------------------------------------------------------------------------
# gui/ — the weekly 16:9 view.
#
# Two halves, built separately on purpose:
#
#   klend_ario_view    the PURE half — layout, local-day resolution, theme and
#                      the draw-op scene. No Vulkan, no window, no OS graphics.
#                      Always built, always tested, on any machine.
#
#   klend_ario_gui     the WINDOW half — vk_canvas_wayland + app_shell_wayland,
#                      the scene-to-Canvas adapter and the capture tool. Gated on
#                      KLEND_BUILD_GUI because it needs the Vulkan SDK, the
#                      Slang compiler and the Wayland/xkb development packages.
#
# Until Phase 4's renderer landed, only the geometry existed; the scene is the
# tested visual contract that makes the renderer a thin mapping rather than the
# place where colour, labels and truncation were decided untested.
# ---------------------------------------------------------------------------
add_library(klend_ario_view STATIC
    src/week_layout.cc
    src/local_time.cc
    src/editor.cc
    src/editor_store.cc
    src/editor_scene.cc
    src/theme.cc
    src/scene.cc
    src/week_store.cc
    src/text_inputs.cc
    src/refresh.cc)

target_include_directories(klend_ario_view PUBLIC src)
target_link_libraries(klend_ario_view PUBLIC klend_ario_core)

if(MSVC)
    target_compile_options(klend_ario_view PRIVATE /W3 /utf-8)
else()
    target_compile_options(klend_ario_view PRIVATE -Wall)
endif()

# ---------------------------------------------------------------------------
# The window half. Gated on KLEND_BUILD_GUI because it needs the Vulkan SDK,
# the Slang compiler and the Wayland/xkb development packages — none of which
# the pure tests above require.
#
# Everything here is a CONSUMER of the two framework submodules:
#   vk_canvas_engine/_text/_ui          shapes + GPU, text (TextCanvas), toolkit
#   vk_canvas_wayland                   the Wayland window
#   app_shell / app_shell_wayland       the Host/AppView seam and paths
# ---------------------------------------------------------------------------
if(KLEND_BUILD_GUI AND NOT KLEND_GLUE_LINUX_DIR)
    message(WARNING "KLEND_BUILD_GUI is ON but KLEND_GLUE_LINUX_DIR is empty: the Wayland glue lives in the platform "
                    "repository (or test_VkCanvasLbLaw/glue/linux); the window half is NOT built.")
endif()
if(KLEND_BUILD_GUI AND KLEND_GLUE_LINUX_DIR)
    # VK_CANVAS_DIR / FONT_ENGINE_DIR: the bundled submodules, defined in the root CMakeLists.txt.

    # What this application tells its shell. The state dir stays "beside the
    # executable" (app_shell's default) because the database deliberately does
    # NOT live here — it is in arc::fs's state dir, and this is only the log.
    set(APP_SHELL_APP_NAME  "klend_ario"     CACHE STRING "" FORCE)
    set(APP_SHELL_WIN_CLASS "KlendArioMain"  CACHE STRING "" FORCE)
    set(APP_SHELL_WINDOW_TITLE "Klend-ario"  CACHE STRING "" FORCE)
    set(APP_SHELL_APP_ID       "klend-ario"  CACHE STRING "" FORCE)

    add_subdirectory(${VK_CANVAS_DIR} ${CMAKE_BINARY_DIR}/vk_canvas_build)
    add_subdirectory(${VK_CANVAS_DIR}/app_shell ${CMAKE_BINARY_DIR}/app_shell_build)

    if(WIN32 OR ANDROID)
        message(FATAL_ERROR
            "klend_ario_gui is Linux/Wayland first (desktop-first, AGENTS.md §2.9). "
            "WIN32/ANDROID need their own host wiring before this can build.")
    endif()
    add_subdirectory(${KLEND_GLUE_LINUX_DIR} ${CMAKE_BINARY_DIR}/vk_canvas_linux_build)   # vk_canvas_wayland, app_shell_wayland
    # (vk_canvas_capture, the headless screenshot runner, is dev tooling: test_Klendario builds it.)

    # The UI text-size floor, computed from the faces this app actually ships
    # (one). The consolidated app_shell no longer consumes the generated header;
    # this app's week view still reads kMinReadableTextSizePx directly, so the
    # consumers of the header below depend on the generator instead.
    include(AppShellMinTextSize)
    app_shell_generate_min_text_size(${PROJECT_SOURCE_DIR}/assets/fonts/ui/ui.otf)

    # Shaders: the canvas passes (overlay/image/shape/composite + tiling and
    # coverage) live in vk_canvas/shaders_src; the font engine owns only the text
    # ones (text_*, glyph_*). Compiled next to the build tree, then copied beside
    # the exe, which is where FileAssetReader looks.
    include(${VK_CANVAS_DIR}/cmake/VceShaders.cmake)
    if(NOT WIN32 AND NOT EXISTS "${VCE_SLANGC}")
        find_program(KLEND_SLANGC slangc)
        if(KLEND_SLANGC)
            set(VCE_SLANGC "${KLEND_SLANGC}" CACHE FILEPATH "Slang compiler (slangc)" FORCE)
        else()
            message(FATAL_ERROR "slangc not found; set -DVCE_SLANGC=/path/to/slangc")
        endif()
    endif()
    vce_compile_slang(compile_font_shaders
        ${CMAKE_BINARY_DIR}/assets/shaders
        ${FONT_ENGINE_DIR}/shaders_src
        text_vert text_frag glyph_area glyph_resolve)
    # Compute entry points need the explicit stage.
    vce_compile_slang_stage(compile_font_compute_shaders
        ${CMAKE_BINARY_DIR}/assets/shaders
        ${VK_CANVAS_DIR}/shaders_src
        compute tiling coverage)
    vce_compile_slang(compile_canvas_shaders
        ${CMAKE_BINARY_DIR}/assets/shaders
        ${VK_CANVAS_DIR}/shaders_src
        composite_vert composite_frag
        overlay_vert overlay_frag image_vert image_frag shape_vert shape_frag)

    # -----------------------------------------------------------------------
    # klend_ario_gui — the weekly view window.
    # -----------------------------------------------------------------------
    add_executable(klend_ario_gui
        src/gui_main.cc
        src/week_view.cc
        src/scene_render.cc
        src/stb_write_impl.cc)

    target_link_libraries(klend_ario_gui PRIVATE
        klend_ario_view
        klend_ario_core
        app_shell
        app_shell_wayland
        vk_canvas_engine
        vk_canvas_text
        vk_canvas_ui
        vk_canvas_wayland)

    # stb_image_write.h (F12 screenshot) comes from the canvas repo's img_decode_kit.
    target_include_directories(klend_ario_gui PRIVATE ${CMAKE_BINARY_DIR}/generated
        ${VK_CANVAS_DIR}/first_party/img_decode_kit)
    target_compile_definitions(klend_ario_gui PRIVATE KLEND_ARIO_VERSION="${PROJECT_VERSION}")
    target_compile_options(klend_ario_gui PRIVATE -Wall)
    add_dependencies(klend_ario_gui compile_font_shaders compile_font_compute_shaders compile_canvas_shaders generate_ui_min_text_size)

    # Fonts and shaders beside the executable. A custom target rather than
    # install rules: the build tree has to be runnable, which is how this app
    # has been exercised from the start. Both executables in this directory
    # depend on it, so either one can be built on its own.
    add_custom_target(klend_ario_gui_assets ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:klend_ario_gui>/assets
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:klend_ario_gui>/fonts
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_BINARY_DIR}/assets $<TARGET_FILE_DIR:klend_ario_gui>/assets
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${PROJECT_SOURCE_DIR}/assets/fonts/ui $<TARGET_FILE_DIR:klend_ario_gui>/fonts/ui
        COMMENT "Copying fonts and shaders next to klend_ario_gui")
    add_dependencies(klend_ario_gui_assets compile_font_shaders compile_font_compute_shaders compile_canvas_shaders)
    add_dependencies(klend_ario_gui klend_ario_gui_assets)

    # klend_ario_capture and klend_ario_edit_bench (dev tooling / benchmark) now live in
    # the sibling repository test_Klendario, which builds them against these targets.
endif()

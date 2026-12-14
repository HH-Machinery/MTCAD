#include <cstdint>
#include <cstring>
#include <array>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

#include "version.h"

// Kernel
#include "mtkernel/kernel.h"

// Managers
#include "managers/path_manager.h"

// ImCore
#include "imcore/about_window.h"
#include "imcore/application.h"
#include "imcore/high_performance_gpu.h"
#include "imcore/icon_manager.h"
#include "imcore/navbar.h"
#include "imcore/shortcut_manager.h"
#include "imcore/theme_manager.h"
#include "imcore/vulkan_runtime.h"
#include "imcore/window_mode.h"
#include "imcore/window_registry.h"
#include "imcore/workspace_browser_window.h"

// App
#include "runtime/icon_bootstrap.h"
#include "runtime/settings_io.h"

// Windows
#include "windows/settings_window.h"
#include "windows/extrude_window.h"
#include "windows/tool_window.h"
#include "windows/toolbar_window.h"
#include "windows/viewport_window.h"

// Tools
#include "tools/tools_init.h"
#include "tools/tool_manager.h"

// Imgui
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_vulkan.h"

// SDL
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

// Windows specific macros
#if defined(_WIN32)
#include <shlobj.h>
#ifndef MTCAD_PREFER_HIGH_PERFORMANCE_GPU
#define MTCAD_PREFER_HIGH_PERFORMANCE_GPU 1
#endif
#endif

// Enable high performance GPU on Windows
#if defined(_WIN32) && (MTCAD_PREFER_HIGH_PERFORMANCE_GPU != 0)
IMCORE_PREFER_HIGH_PERFORMANCE_GPU()
#endif

static float clampf(float v, float min_v, float max_v) {
    if (v < min_v) {
        return min_v;
    }
    if (v > max_v) {
        return max_v;
    }
    return v;
}

static ImGuiMouseButton pan_button_from_index(int index) {
    switch (index) {
        case 0: return ImGuiMouseButton_Left;
        case 1: return ImGuiMouseButton_Right;
        case 2: return ImGuiMouseButton_Middle;
        default: return ImGuiMouseButton_Right;
    }
}

static ImGuiMouseButton orbit_button_from_index(int index) {
    switch (index) {
        case 0: return ImGuiMouseButton_Left;
        case 1: return ImGuiMouseButton_Right;
        case 2: return ImGuiMouseButton_Middle;
        default: return ImGuiMouseButton_Right;
    }
}


enum class AppIcon {
    Settings = 0,
    File,
    Panel,
    Save,
    Undo,
    Redo,
    Help,
    Camera,
    Grid,
    Folder,
    Extrude,
    Revolve,
    Hole,
    PressPull,
    Chamfer,
    Fillet,
    Shell,
    Combine,
    SplitBody,
    Plane,
    Axes,
    Measure,
    Section,
    Interference,
    Point,
    Mirror,
    Line,
    Rectangle,
    Circle,
    Arc,
    Text,
    Count,
};

struct IconSlot {
    const char* name = "";
    std::string path;
    IconTexture texture = {};
    bool loaded = false;
};

static constexpr size_t k_app_icon_count = (size_t)AppIcon::Count;

static constexpr size_t icon_slot_index(AppIcon icon) {
    return (size_t)icon;
}

int main() {
    const std::filesystem::path settings_dir = get_settings_directory();
    const std::filesystem::path user_settings_file = settings_dir / "user_settings.ini";
    const std::filesystem::path imgui_ini_file = settings_dir / "imgui.ini";

    const std::filesystem::path app_data_directory = get_app_data_directory();
    const std::string themes_directory = (app_data_directory / "themes").string();
    initialize_theme_manager(themes_directory.c_str());
    UserSettings applied_settings;
    applied_settings.window_x = SDL_WINDOWPOS_CENTERED;
    applied_settings.window_y = SDL_WINDOWPOS_CENTERED;
    mtcad::runtime::ApplyDefaultShortcuts(&applied_settings);
    mtcad::runtime::LoadUserSettingsIni(user_settings_file.string().c_str(), &applied_settings);
    mtcad::runtime::EnsureDefaultImGuiIni(settings_dir);

    set_icon_color_mode(IconColorMode::TintAtDraw);

    const mtcad_application_version application_version = mtcad_application_get_version();
    const mtkernel_version kernel_version = mtkernel_get_version();

    imcore::AppConfig app_config;
    app_config.title = "MTCAD";
    app_config.sdl_init_flags = SDL_INIT_GAMEPAD;
    app_config.window_width = applied_settings.window_width;
    app_config.window_height = applied_settings.window_height;
    app_config.window_x = applied_settings.window_x;
    app_config.window_y = applied_settings.window_y;
    app_config.window_mode = applied_settings.window_fullscreen
        ? static_cast<int>(imcore::WindowMode::Fullscreen)
        : static_cast<int>(imcore::WindowMode::Windowed);
    app_config.window_icon_path = (app_data_directory / "icons" / "mtcad.png").string();
    app_config.imgui_ini_path = imgui_ini_file.string();
    app_config.vsync_enabled = false;
    app_config.vulkan_app_info.application_name = "MTCAD";
    app_config.vulkan_app_info.application_version = VK_MAKE_VERSION(application_version.major, application_version.minor, application_version.patch);
    app_config.vulkan_app_info.engine_name = "MTKernel";
    app_config.vulkan_app_info.engine_version = VK_MAKE_API_VERSION(0, kernel_version.major, kernel_version.minor, kernel_version.patch);
    app_config.on_imgui_context_created = [&applied_settings]() {
        apply_imgui_theme(applied_settings.theme_index);
    };

    imcore::Application app;
    if (!app.Init(app_config)) {
        return 1;
    }
    SDL_Window* window = app.GetWindow();
    ImGuiIO& io = ImGui::GetIO();
    app.SetClearColor(ImVec4(0.10f, 0.11f, 0.13f, 1.0f));

    ImVec4 selected_theme_icon_tint;
    if (get_theme_icon_tint(applied_settings.theme_index, &selected_theme_icon_tint)) {
        set_icon_loader_black_recolor(&selected_theme_icon_tint);
    } else {
        set_icon_loader_black_recolor(nullptr);
    }

    std::array<IconSlot, k_app_icon_count> icons = {{
        {"settings"},
        {"file"},
        {"panel"},
        {"save"},
        {"undo"},
        {"redo"},
        {"help"},
        {"camera"},
        {"grid"},
        {"folder"},
        {"extrude"},
        {"revolve"},
        {"hole"},
        {"press_pull"},
        {"chamfer"},
        {"fillet"},
        {"shell"},
        {"combine"},
        {"split_body"},
        {"plane"},
        {"axes"},
        {"measure"},
        {"section"},
        {"interference"},
        {"point"},
        {"mirror"},
        {"line"},
        {"rectangle"},
        {"circle"},
        {"arc"},
        {"text"},
    }};

    auto icon_slot = [&](AppIcon icon) -> IconSlot& {
        return icons[icon_slot_index(icon)];
    };

    for (IconSlot& slot : icons) {
        slot.path = mtcad::runtime::ResolveIconPath(slot.name);
        if (!slot.path.empty()) {
            slot.loaded = app.LoadIconTexture(slot.path.c_str(), &slot.texture);
        }
    }

    mtcad::InitializeTools();

    WorkspaceBrowserWindow workspace_browser_window;
    ToolbarWindow toolbar_window;
    ViewportWindow viewport_window;
    SettingsWindow settings_window;
    AboutWindow about_window;
    imcore::Navbar navbar;
    about_window.SetVersionLines({
        {"Application", std::to_string(application_version.major) + "." + std::to_string(application_version.minor) + "." + std::to_string(application_version.patch)},
        {"Kernel", std::to_string(kernel_version.major) + "." + std::to_string(kernel_version.minor) + "." + std::to_string(kernel_version.patch)},
    });
    mtcad::SketchPaletteWindow tool_window;
    mtcad::ExtrudePaletteWindow extrude_window;

    auto apply_loaded_icon_textures = [&]() {
        struct ToolbarIconBinding {
            AppIcon icon;
            ToolbarWindow::IconId toolbar_icon;
        };

        const std::array<ToolbarIconBinding, 21> toolbar_icon_bindings = {{
            {AppIcon::Extrude, ToolbarWindow::IconId::Extrude},
            {AppIcon::Revolve, ToolbarWindow::IconId::Revolve},
            {AppIcon::Hole, ToolbarWindow::IconId::Hole},
            {AppIcon::PressPull, ToolbarWindow::IconId::PressPull},
            {AppIcon::Chamfer, ToolbarWindow::IconId::Chamfer},
            {AppIcon::Fillet, ToolbarWindow::IconId::Fillet},
            {AppIcon::Shell, ToolbarWindow::IconId::Shell},
            {AppIcon::Combine, ToolbarWindow::IconId::Combine},
            {AppIcon::SplitBody, ToolbarWindow::IconId::SplitBody},
            {AppIcon::Plane, ToolbarWindow::IconId::Plane},
            {AppIcon::Axes, ToolbarWindow::IconId::Axes},
            {AppIcon::Point, ToolbarWindow::IconId::Point},
            {AppIcon::Measure, ToolbarWindow::IconId::Measure},
            {AppIcon::Interference, ToolbarWindow::IconId::Interference},
            {AppIcon::Section, ToolbarWindow::IconId::Section},
            {AppIcon::Line, ToolbarWindow::IconId::Line},
            {AppIcon::Rectangle, ToolbarWindow::IconId::Rectangle},
            {AppIcon::Circle, ToolbarWindow::IconId::Circle},
            {AppIcon::Arc, ToolbarWindow::IconId::Arc},
            {AppIcon::Text, ToolbarWindow::IconId::Text},
            {AppIcon::Mirror, ToolbarWindow::IconId::Mirror},
        }};

        auto icon_texture_id = [&](AppIcon icon) -> ImTextureID {
            const IconSlot& slot = icon_slot(icon);
            return slot.loaded ? (ImTextureID)slot.texture.descriptor_set : (ImTextureID)0;
        };

        viewport_window.SetSettingsIconTexture(icon_texture_id(AppIcon::Settings));
        viewport_window.SetCameraIconTexture(icon_texture_id(AppIcon::Camera));
        viewport_window.SetGridIconTexture(icon_texture_id(AppIcon::Grid));
        workspace_browser_window.SetFolderIconTexture(icon_texture_id(AppIcon::Folder));

        for (const ToolbarIconBinding& binding : toolbar_icon_bindings) {
            toolbar_window.SetIconTexture(binding.toolbar_icon, icon_texture_id(binding.icon));
        }
    };

    float ui_text_scale = applied_settings.text_scale;
    float ui_icon_scale = applied_settings.icon_scale;
    bool use_icons_in_navbar = applied_settings.use_icons_in_navbar;
    viewport_window.SetPanButton(pan_button_from_index(applied_settings.viewport_pan_button));
    viewport_window.SetOrbitButton(orbit_button_from_index(applied_settings.viewport_orbit_button));
    apply_loaded_icon_textures();
    toolbar_window.SetIconScale(ui_icon_scale);
    workspace_browser_window.SetRootDirectory(applied_settings.workspace_root);
    if (applied_settings.keyboard_navigation_enabled) {
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    } else {
        io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
    }

    UserSettings pending_settings = applied_settings;
    int current_icon_theme_index = clamp_theme_index(applied_settings.theme_index);
    bool was_settings_window_open = false;

    imcore::WindowRegistry window_registry;
    window_registry.AddRenderer([&workspace_browser_window](const ImGuiIO& frame_io) {
        workspace_browser_window.Render(frame_io);
    });
    window_registry.AddRenderer([&toolbar_window](const ImGuiIO& frame_io) {
        toolbar_window.Render(frame_io);
    });
    window_registry.AddRenderer([&viewport_window](const ImGuiIO& frame_io) {
        viewport_window.Render(frame_io);
    });
    window_registry.AddRenderer([&about_window, window](const ImGuiIO&) {
        about_window.Render(window);
    });

    window_registry.AddWindow("General", "", "Workspace Browser", workspace_browser_window);
    window_registry.AddWindow("Modeling windows", "Modeling Panels", "Viewport", viewport_window);
    window_registry.AddWindow("Modeling windows", "Modeling Panels", "Toolbar", toolbar_window);
    window_registry.AddCloseAllAction("Helper windows/tools", "Close All Panels");

    bool show_settings_window = false;
    bool shortcut_new_was_down = false;
    bool shortcut_open_was_down = false;
    bool shortcut_save_was_down = false;
    bool shortcut_undo_was_down = false;
    bool shortcut_redo_was_down = false;
    bool shortcut_settings_was_down = false;
    bool shortcut_about_was_down = false;
    bool shortcut_create_sketch_was_down = false;
    bool shortcut_finish_sketch_was_down = false;
    bool shortcut_extrude_was_down = false;
    bool shortcut_revolve_was_down = false;
    bool shortcut_line_was_down = false;
    bool shortcut_rectangle_was_down = false;
    bool shortcut_circle_was_down = false;

    while (app.BeginFrame()) {
        io.FontGlobalScale = ui_text_scale;

        const bool shortcut_capture_active = settings_window.IsCapturingShortcut();
        const bool shortcuts_blocked = shortcut_capture_active || io.WantTextInput;
        auto consume_shortcut_press = [&](const ShortcutChord& chord, bool* was_down) {
            const bool is_down = !shortcuts_blocked && IsShortcutDown(chord);
            const bool fired = is_down && !(*was_down);
            *was_down = is_down;
            return fired;
        };

        const bool shortcut_new_pressed = consume_shortcut_press(applied_settings.shortcut_new, &shortcut_new_was_down);
        const bool shortcut_open_pressed = consume_shortcut_press(applied_settings.shortcut_open, &shortcut_open_was_down);
        const bool shortcut_save_pressed = consume_shortcut_press(applied_settings.shortcut_save, &shortcut_save_was_down);
        const bool shortcut_undo_pressed = consume_shortcut_press(applied_settings.shortcut_undo, &shortcut_undo_was_down);
        const bool shortcut_redo_pressed = consume_shortcut_press(applied_settings.shortcut_redo, &shortcut_redo_was_down);
        const bool shortcut_settings_pressed = consume_shortcut_press(applied_settings.shortcut_settings, &shortcut_settings_was_down);
        const bool shortcut_about_pressed = consume_shortcut_press(applied_settings.shortcut_about, &shortcut_about_was_down);
        const bool shortcut_create_sketch_pressed = consume_shortcut_press(applied_settings.shortcut_create_sketch, &shortcut_create_sketch_was_down);
        const bool shortcut_finish_sketch_pressed = consume_shortcut_press(applied_settings.shortcut_finish_sketch, &shortcut_finish_sketch_was_down);
        const bool shortcut_extrude_pressed = consume_shortcut_press(applied_settings.shortcut_extrude, &shortcut_extrude_was_down);
        const bool shortcut_revolve_pressed = consume_shortcut_press(applied_settings.shortcut_revolve, &shortcut_revolve_was_down);
        const bool shortcut_line_pressed = consume_shortcut_press(applied_settings.shortcut_line, &shortcut_line_was_down);
        const bool shortcut_rectangle_pressed = consume_shortcut_press(applied_settings.shortcut_rectangle, &shortcut_rectangle_was_down);
        const bool shortcut_circle_pressed = consume_shortcut_press(applied_settings.shortcut_circle, &shortcut_circle_was_down);

        if (shortcut_settings_pressed) {
            show_settings_window = true;
        }
        if (shortcut_about_pressed) {
            about_window.SetOpen(true);
        }
        if (shortcut_create_sketch_pressed) {
            toolbar_window.RequestBeginSketchMode();
            tool_window.Open();
        }
        if (shortcut_finish_sketch_pressed) {
            toolbar_window.RequestBeginSolidMode();
        }
        if (shortcut_extrude_pressed) {
            toolbar_window.RequestSelectTool("Extrude");
        }
        if (shortcut_revolve_pressed) {
            toolbar_window.RequestSelectTool("Revolve");
        }
        if (toolbar_window.IsSketchMode() && shortcut_line_pressed) {
            toolbar_window.RequestSelectTool("Line");
        }
        if (toolbar_window.IsSketchMode() && shortcut_rectangle_pressed) {
            toolbar_window.RequestSelectTool("Rectangle");
        }
        if (toolbar_window.IsSketchMode() && shortcut_circle_pressed) {
            toolbar_window.RequestSelectTool("Circle");
        }

        const std::string shortcut_new_label = ShortcutToDisplayString(applied_settings.shortcut_new);
        const std::string shortcut_open_label = ShortcutToDisplayString(applied_settings.shortcut_open);
        const std::string shortcut_save_label = ShortcutToDisplayString(applied_settings.shortcut_save);
        const std::string shortcut_undo_label = ShortcutToDisplayString(applied_settings.shortcut_undo);
        const std::string shortcut_redo_label = ShortcutToDisplayString(applied_settings.shortcut_redo);
        const std::string shortcut_about_label = ShortcutToDisplayString(applied_settings.shortcut_about);

        bool trigger_new_action = shortcut_new_pressed;
        bool trigger_open_action = shortcut_open_pressed;
        bool trigger_save_action = shortcut_save_pressed;
        bool trigger_undo_action = shortcut_undo_pressed;
        bool trigger_redo_action = shortcut_redo_pressed;

        imcore::NavbarStyle navbar_style;
        navbar_style.layout = imcore::NavbarStyle::Layout::Buttons;
        navbar_style.use_icons = use_icons_in_navbar;
        navbar_style.icon_scale = ui_icon_scale;

        auto navbar_icon = [&](AppIcon icon) -> ImTextureID {
            const IconSlot& slot = icon_slot(icon);
            return (slot.loaded && slot.texture.descriptor_set != VK_NULL_HANDLE) ? (ImTextureID)slot.texture.descriptor_set : (ImTextureID)0;
        };

        imcore::DrawMainDockspace("MTCAD Workspace", "MTCAD_Dockspace");

        if (navbar.Begin(navbar_style))
        {
            const bool open_file_popup = trigger_new_action || trigger_open_action || trigger_save_action;
            if (navbar.BeginDropdown({.id = "file", .label = "File", .icon = navbar_icon(AppIcon::File), .open_requested = open_file_popup})) {
                if (ImGui::MenuItem("New", shortcut_new_label.c_str()) || trigger_new_action) {
                    //create_new_show();
                    trigger_new_action = false;
                }
                if (ImGui::MenuItem("Open...", shortcut_open_label.c_str()) || trigger_open_action) {
                    //request_open_show_dialog();
                    trigger_open_action = false;
                }
                if (ImGui::MenuItem("Save", shortcut_save_label.c_str()) || trigger_save_action) {
                    //save_current_show(false);
                    trigger_save_action = false;
                }
                if (ImGui::MenuItem("Save As...")) {
                    //request_save_show_as_dialog(false);
                }
                navbar.EndDropdown();
            }

            if (navbar.BeginDropdown({.id = "panel", .label = "Panel", .icon = navbar_icon(AppIcon::Panel)})) {
                window_registry.DrawMenuContents();
                navbar.EndDropdown();
            }

            if (navbar.Button({.id = "save", .label = "Save", .icon = navbar_icon(AppIcon::Save)})) {
                // Do save stuff here
            }

            const bool open_undo_popup = trigger_undo_action;
            trigger_undo_action = false;
            if (navbar.BeginDropdown({.id = "undo", .label = "Undo", .icon = navbar_icon(AppIcon::Undo), .open_requested = open_undo_popup})) {
                if (ImGui::MenuItem("Undo", shortcut_undo_label.c_str())) {
                    // TODO: route to undo command stack.
                }
                ImGui::Separator();
                ImGui::MenuItem("No actions in history", nullptr, false, false);
                navbar.EndDropdown();
            }

            const bool open_redo_popup = trigger_redo_action;
            trigger_redo_action = false;
            if (navbar.BeginDropdown({.id = "redo", .label = "Redo", .icon = navbar_icon(AppIcon::Redo), .open_requested = open_redo_popup})) {
                if (ImGui::MenuItem("Redo", shortcut_redo_label.c_str())) {
                    // TODO: route to redo command stack.
                }
                ImGui::Separator();
                ImGui::MenuItem("No actions in history", nullptr, false, false);
                navbar.EndDropdown();
            }

            // Right-aligned items are submitted from the right edge inwards.
            if (navbar.Button({.id = "settings", .label = "Cfg", .tooltip = "Settings", .icon = navbar_icon(AppIcon::Settings), .align_right = true})) {
                show_settings_window = true;
            }

            if (navbar.BeginDropdown({.id = "help", .label = "Help", .icon = navbar_icon(AppIcon::Help), .align_right = true})) {
                if (ImGui::MenuItem("About", shortcut_about_label.c_str()) || shortcut_about_pressed) {
                    about_window.SetOpen(true);
                }
                navbar.EndDropdown();
            }
            navbar.End();
        }

        if (show_settings_window && !was_settings_window_open) {
            pending_settings = applied_settings;
        }

        if (show_settings_window) {
            pending_settings.text_scale = clampf(pending_settings.text_scale, 0.80f, 2.00f);
            pending_settings.icon_scale = clampf(pending_settings.icon_scale, 0.80f, 2.00f);
            pending_settings.theme_index = clamp_theme_index(pending_settings.theme_index);
            ui_text_scale = pending_settings.text_scale;
            ui_icon_scale = pending_settings.icon_scale;
            use_icons_in_navbar = pending_settings.use_icons_in_navbar;
            apply_imgui_theme(pending_settings.theme_index);

            bool settings_open = show_settings_window;
            const SettingsWindowResult settings_result = settings_window.Render(&settings_open, &pending_settings);

            if (settings_result.apply_pressed) {
                pending_settings.text_scale = clampf(pending_settings.text_scale, 0.80f, 2.00f);
                pending_settings.icon_scale = clampf(pending_settings.icon_scale, 0.80f, 2.00f);
                pending_settings.theme_index = clamp_theme_index(pending_settings.theme_index);
                if (pending_settings.viewport_pan_button < 0 || pending_settings.viewport_pan_button > 2) {
                    pending_settings.viewport_pan_button = 0;
                }
                if (pending_settings.viewport_orbit_button < 0 || pending_settings.viewport_orbit_button > 2) {
                    pending_settings.viewport_orbit_button = 1;
                }

                applied_settings = pending_settings;
                ui_text_scale = applied_settings.text_scale;
                ui_icon_scale = applied_settings.icon_scale;
                use_icons_in_navbar = applied_settings.use_icons_in_navbar;
                apply_imgui_theme(applied_settings.theme_index);
                viewport_window.SetPanButton(pan_button_from_index(applied_settings.viewport_pan_button));
                viewport_window.SetOrbitButton(orbit_button_from_index(applied_settings.viewport_orbit_button));
                workspace_browser_window.SetRootDirectory(applied_settings.workspace_root);

                if (applied_settings.keyboard_navigation_enabled) {
                    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
                } else {
                    io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableKeyboard;
                }

                mtcad::runtime::SaveUserSettingsIni(user_settings_file.string().c_str(), applied_settings);
            }

            if (settings_result.cancel_pressed || !settings_open) {
                pending_settings = applied_settings;
                ui_text_scale = applied_settings.text_scale;
                ui_icon_scale = applied_settings.icon_scale;
                use_icons_in_navbar = applied_settings.use_icons_in_navbar;
                apply_imgui_theme(applied_settings.theme_index);
            }
            show_settings_window = settings_open;
        }

        was_settings_window_open = show_settings_window;

        const int desired_icon_theme_index = clamp_theme_index(show_settings_window ? pending_settings.theme_index : applied_settings.theme_index);
        if (desired_icon_theme_index != current_icon_theme_index) {
            ImVec4 icon_tint;
            if (get_theme_icon_tint(desired_icon_theme_index, &icon_tint)) {
                set_icon_loader_black_recolor(&icon_tint);
            } else {
                set_icon_loader_black_recolor(nullptr);
            }
            current_icon_theme_index = desired_icon_theme_index;
        }

        toolbar_window.SetIconScale(ui_icon_scale);

        window_registry.RenderAll(io);

        if (toolbar_window.ConsumeBeginSketchRequest()) {
            viewport_window.SetAwaitingSketchPlaneSelection(true);
            extrude_window.Close();
        }

        if (toolbar_window.ConsumeBeginSolidModeRequest()) {
            toolbar_window.SetSketchMode(false);
            viewport_window.FinishSketchMode();
            viewport_window.SetSolidMode(true);
            tool_window.Close();
            extrude_window.Close();
        }
        
        ViewportWindow::SketchPlane selected_plane = ViewportWindow::SketchPlane_None;
        if (viewport_window.ConsumeSelectedSketchPlane(&selected_plane)) {
            toolbar_window.SetSketchMode(true);
            viewport_window.SetSketchMode(true, selected_plane);
            tool_window.Open();
            extrude_window.Close();
        }

        const char* selected_tool_name = nullptr;
        if (toolbar_window.ConsumeSelectedTool(&selected_tool_name)) {
            if (selected_tool_name != nullptr && std::strcmp(selected_tool_name, "Line") == 0) {
                extrude_window.Close();
                viewport_window.StartLineDrawing();
            } else if (selected_tool_name != nullptr && std::strcmp(selected_tool_name, "Rectangle") == 0) {
                extrude_window.Close();
                viewport_window.StartRectangleDrawing();
            } else if (selected_tool_name != nullptr && std::strcmp(selected_tool_name, "Circle") == 0) {
                extrude_window.Close();
                viewport_window.StartCircleDrawing();
            } else if (selected_tool_name != nullptr && std::strcmp(selected_tool_name, "Extrude") == 0) {
                tool_window.Close();
                extrude_window.ClearSourceProfiles();
                extrude_window.Open();
            } else {
                extrude_window.Close();
                viewport_window.CancelLineDrawing();
            }
        }

        if (tool_window.ConsumeFinishSketch()) {
            toolbar_window.SetSketchMode(false);
            viewport_window.FinishSketchMode();
            viewport_window.SetSolidMode(true);
            tool_window.Close();
            extrude_window.Close();
        }

        if (tool_window.ConsumeCancelSketch()) {
            toolbar_window.SetSketchMode(false);
            viewport_window.CancelSketchMode();
            viewport_window.SetSolidMode(true);
            tool_window.Close();
            extrude_window.Close();
        }

        if (extrude_window.ConsumeApplyExtrude()) {
            bool applied_body = false;
            if (extrude_window.HasAppliedPreviewBodies()) {
                std::vector<std::vector<ViewportWindow::Vec3>> body_polygons;
                const auto& preview_polygons = extrude_window.GetAppliedPreviewBodyPolygonsWorld();
                body_polygons.reserve(preview_polygons.size());
                for (const auto& preview_points : preview_polygons) {
                    std::vector<ViewportWindow::Vec3> body_points;
                    body_points.reserve(preview_points.size());
                    for (const auto& point : preview_points) {
                        body_points.push_back({point.x, point.y, point.z});
                    }
                    if (body_points.size() >= 3) {
                        body_polygons.push_back(body_points);
                    }
                }
                if (!body_polygons.empty()) {
                    viewport_window.SetExtrudedBodyFinalBatch(body_polygons, extrude_window.GetAppliedPreviewBodyDepthWorld());
                    applied_body = true;
                }
            }
            viewport_window.ClearExtrudedBodyPreview();
            if (!applied_body) {
                viewport_window.ClearExtrudedBodyFinal();
            }
            extrude_window.Close();
        }

        if (extrude_window.ConsumeCancelExtrude()) {
            extrude_window.Close();
        }

        ImVec2 viewport_canvas_pos;
        ImVec2 viewport_canvas_size;
        if (viewport_window.GetCanvasRect(&viewport_canvas_pos, &viewport_canvas_size)) {
            std::vector<int> selected_fill_ids;
            std::vector<std::vector<ViewportWindow::Vec3>> selected_polygons_world_points;
            if (extrude_window.IsOpen()) {
                extrude_window.ClearSourceProfiles();
                if (viewport_window.GetSelectedFillProfiles(&selected_fill_ids, &selected_polygons_world_points)) {
                    for (size_t i = 0; i < selected_polygons_world_points.size(); ++i) {
                        std::vector<mtcad::ExtrudePoint3D> source_points;
                        source_points.reserve(selected_polygons_world_points[i].size());
                        for (const auto& point : selected_polygons_world_points[i]) {
                            source_points.push_back({point.x, point.y, point.z});
                        }
                        extrude_window.AddSourceProfile(selected_fill_ids[i], source_points);
                    }
                }
            }
            tool_window.Render(viewport_canvas_pos, viewport_canvas_size);

            const mtcad::SketchPaletteSettings& palette_settings = tool_window.GetSettings();
            viewport_window.SetSketchGridVisible(palette_settings.show_grid);
            viewport_window.SetSnapToGridEnabled(palette_settings.show_snap);

            extrude_window.Render(viewport_canvas_pos, viewport_canvas_size);

            if (extrude_window.IsOpen() && extrude_window.HasPreviewBodies()) {
                std::vector<std::vector<ViewportWindow::Vec3>> body_polygons;
                const auto& preview_polygons = extrude_window.GetPreviewBodyPolygonsWorld();
                body_polygons.reserve(preview_polygons.size());
                for (const auto& preview_points : preview_polygons) {
                    std::vector<ViewportWindow::Vec3> body_points;
                    body_points.reserve(preview_points.size());
                    for (const auto& point : preview_points) {
                        body_points.push_back({point.x, point.y, point.z});
                    }
                    if (body_points.size() >= 3) {
                        body_polygons.push_back(body_points);
                    }
                }
                viewport_window.SetExtrudedBodyPreviewBatch(body_polygons, extrude_window.GetPreviewBodyDepthWorld());
            } else {
                viewport_window.ClearExtrudedBodyPreview();
            }
        }

        app.EndFrame();
    }

    const imcore::WindowState window_state = app.GetWindowState();
    applied_settings.window_x = window_state.x;
    applied_settings.window_y = window_state.y;
    if (window_state.width >= 640) {
        applied_settings.window_width = window_state.width;
    }
    if (window_state.height >= 480) {
        applied_settings.window_height = window_state.height;
    }
    applied_settings.window_fullscreen = (window_state.mode == static_cast<int>(imcore::WindowMode::Fullscreen));
    mtcad::runtime::SaveUserSettingsIni(user_settings_file.string().c_str(), applied_settings);

    app.WaitIdle();
    for (IconSlot& slot : icons) {
        app.DestroyIconTexture(&slot.texture);
    }

    app.Shutdown();
    return 0;
}

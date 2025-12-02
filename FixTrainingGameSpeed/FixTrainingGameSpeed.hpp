#pragma once

#include "bakkesmod/plugin/bakkesmodplugin.h"
#include "bakkesmod/plugin/PluginSettingsWindow.h"

#include "imgui.h"
#include "imgui_internal.h"

#include "bm_helper.hpp"
#include "HookedEvents.hpp"

#include "PersistentManagedCVarStorage.hpp"

#include "bakkesmod/wrappers/MatchmakingWrapper.h"

// registerCvar([req] name,[req] default_value,[req] description, searchable, has_min,
// min, has_max, max, save_to_cfg)
#define LIST_OF_PLUGIN_CVARS X(enabled, "1", "Governs whether the FixGamespeed BakkesMod plugin is enabled.", true)
#include "CVarManager.hpp"

class FixTrainingGameSpeed : public BakkesMod::Plugin::BakkesModPlugin, public BakkesMod::Plugin::PluginSettingsWindow {
private:
      void add_notifier(std::string cmd_name, std::function<void(std::vector<std::string>)> do_func, std::string desc)
            const {
            /// <summary>
            /// HELPER FOR REGISTERING A (SETTER) NOTIFIER IN CVARMANAGER  *
            /// </summary>
            /// <param name="cmd_name"></param>
            /// <param name="do_func"></param>
            /// <param name="desc"></param>
            cvarManager->registerNotifier(CVarManager::instance().get_cvar_prefix() + cmd_name, do_func, desc, NULL);
      }

      std::unique_ptr<PersistentManagedCVarStorage> cvar_storage;

      bool  plugin_enabled        = false;
      bool  last_set_through_game = false;
      float training_game_speed   = 1.0f;

      void init_cvars();
      void init_hooks();

      void enable_plugin();
      void disable_plugin();

      void change_gamespeed();

public:
      void onLoad() override;
      void onUnload() override;

      void        RenderSettings() override;
      std::string GetPluginName() override;
      void        SetImGuiContext(uintptr_t ctx) override;
};

// clang-format off
#include <Windows.h>
#include <shellapi.h>
// clang-format on

const ImColor col_white = ImColor {
      ImVec4 {1.0f, 1.0f, 1.0f, 1.0f}
};

/**
 * @brief This is for helping with IMGUI stuff
 *
 *  copied from: https://github.com/ocornut/imgui/discussions/3862
 *
 * @param width total width of items
 * @param alignment where on the line to align
 */
static inline void AlignForWidth(float width, float alignment = 0.5f) {
      float avail = ImGui::GetContentRegionAvail().x;
      float off   = (avail - width) * alignment;
      if (off > 0.0f) { ImGui::SetCursorPosX(ImGui::GetCursorPosX() + off); }
}

/**
 * @brief https://mastodon.gamedev.place/@dougbinks/99009293355650878
 *
 * @param col_ The color the underline should be.
 */
static inline void AddUnderline(ImColor col_) {
      ImVec2 min = ImGui::GetItemRectMin();
      ImVec2 max = ImGui::GetItemRectMax();
      min.y      = max.y;
      ImGui::GetWindowDrawList()->AddLine(min, max, col_, 1.0f);
}

/**
 * @brief taken from https://gist.github.com/dougbinks/ef0962ef6ebe2cadae76c4e9f0586c69
 * "hyperlink urls"
 *
 * @param text_ The shown text.
 * @param URL_ The url accessed after clicking the shown text.
 * @param SameLineBefore_ Should use on the same line before?
 * @param SameLineAfter_ Should use on the same line after?
 */
static inline void TextURL(const char * text_, const char * URL_, uint8_t SameLineBefore_, uint8_t SameLineAfter_) {
      if (1 == SameLineBefore_) { ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x); }
      ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 165, 255, 255));
      ImGui::Text("%s", text_);
      ImGui::PopStyleColor();
      if (ImGui::IsItemHovered()) {
            if (ImGui::IsMouseClicked(0)) {
                  // What if the URL length is greater than int but less than size_t?
                  // well then the program should crash, but this is fine.
                  const int nchar = std::clamp(
                        static_cast<int>(std::strlen(URL_)),
                        0,
                        (std::numeric_limits<int>::max)() - 1);
                  wchar_t * URL = new wchar_t[nchar + 1];
                  wmemset(URL, 0, nchar + 1);
                  MultiByteToWideChar(CP_UTF8, 0, URL_, nchar, URL, nchar);
                  ShellExecuteW(NULL, L"open", URL, NULL, NULL, SW_SHOWNORMAL);

                  delete[] URL;
            }
            AddUnderline(ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered]);
            ImGui::SetTooltip("  Open in browser\n%s", URL_);
      } else {
            AddUnderline(ImGui::GetStyle().Colors[ImGuiCol_Button]);
      }
      if (1 == SameLineAfter_) { ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x); }
}

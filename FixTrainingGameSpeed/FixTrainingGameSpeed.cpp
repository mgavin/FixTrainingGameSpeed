#include <format>
#include "FixTrainingGameSpeed.hpp"

#include "Logger.hpp"

namespace {
namespace log = LOGGER;
};  // namespace

BAKKESMOD_PLUGIN(FixTrainingGameSpeed, "FixTrainingGameSpeed", "1.0.0", /*UNUSED*/ NULL);

/** main program start */

void FixTrainingGameSpeed::onLoad() {
      // initialize things
      HookedEvents::gameWrapper = gameWrapper;
      log::set_cvarmanager(cvarManager);
      log::set_loglevel(log::LOGLEVEL::OFF);

      CVarManager::instance().set_cvar_prefix("ftgs_");
      CVarManager::instance().set_cvarmanager(cvarManager);

      cvar_storage = std::make_unique<PersistentManagedCVarStorage>(this, "ftgs_cvars", true, true);

      init_cvars();
      init_hooks();
}

/**
 * \brief group together the initialization of cvars
 */
void FixTrainingGameSpeed::init_cvars() {
      CVarManager::instance().register_cvars();

      CVarManager::instance().get_cvar_enabled().addOnValueChanged([this](std::string oldValue, CVarWrapper newValue) {
            if (plugin_enabled == newValue.getBoolValue() == true) { return; }
            plugin_enabled = newValue.getBoolValue();
            plugin_enabled ? enable_plugin() : disable_plugin();
      });

#define X(name, ...) cvar_storage->AddCVar(CVarManager::instance().get_cvar_prefix() + #name);
      LIST_OF_PLUGIN_CVARS
#undef X
}

void FixTrainingGameSpeed::init_hooks() {
}

void FixTrainingGameSpeed::enable_plugin() {
      HookedEvents::AddHookedEventWithCaller<ActorWrapper>(
            "Function TAGame.PlayerController_TA.HandleGameplaySettingsSave",
            [this](ActorWrapper unused, void * params, std::string eventName) {
                  /*
                  * Because bakkesmod doesn't have updated settings options available through its api...
                  * have to get it from the game.
                  */
                  struct p_ {
                        struct {
                              unsigned char _[0xE4];
                              float         t;
                              unsigned char __[0x80];
                        } * p;
                  } * p = reinterpret_cast<p_ *>(params);
                  if (p == nullptr) { return; }
                  if (p->p == nullptr) { return; }
                  log::log_debug("p->p->tgs = {}", p->p->t);
                  training_game_speed   = p->p->t;
                  last_set_through_game = true;
                  change_gamespeed();
            },
            true);

      // these next two are available when you're in a game mode with the option available
      HookedEvents::AddHookedEventWithCaller<ActorWrapper>(
            "Function TAGame.GFxData_Settings_TA.SetTrainingGameSpeed",
            [this](ActorWrapper unused, void * params, std::string eventName) {
                  struct parms {
                        unsigned char _[0x8];
                        float         v;
                  } * p = reinterpret_cast<parms *>(params);
                  if (p == nullptr) { return; }
                  training_game_speed   = p->v;
                  last_set_through_game = true;
                  change_gamespeed();
            });

      HookedEvents::AddHookedEventWithCaller<ActorWrapper>(
            "Function TAGame.GFxData_Settings_TA.GetTrainingGameSpeed",
            [this](ActorWrapper unused, void * params, std::string eventName) {
                  struct m_ {
                        unsigned char _[0x218];
                        struct {
                              unsigned char _[0xE4];
                              float         t;  // 0x00E4 (0x0004) [0x0008000000000000]
                              unsigned char __[0x80];
                        } *           mm;
                        unsigned char __[0x108];
                  } * m = reinterpret_cast<m_ *>(unused.memory_address);
                  if (m == nullptr) { return; }
                  if (m->mm == nullptr) { return; }
                  log::log_debug(
                        "last_set_through_game: {}, gd->gsave->TrainingGameSpeed: {}, training_game_speed: {}",
                        last_set_through_game,
                        m->mm->t,
                        training_game_speed);
                  m->mm->t = training_game_speed;
            });

      cvarManager->getCvar("sv_soccar_gamespeed")
            .addOnValueChanged([this](const std::string & oldValue, CVarWrapper newValue) {
                  last_set_through_game = false;
                  training_game_speed   = newValue.getFloatValue();
                  change_gamespeed();
            });
}

void FixTrainingGameSpeed::change_gamespeed() {
      CVarWrapper cvar = cvarManager->getCvar("sv_soccar_gamespeed");
      if (!cvar) { return; }
      ServerWrapper sw = gameWrapper->GetGameEventAsServer();
      if (!sw) { return; }
      PlaylistIds playlist = static_cast<PlaylistIds>(sw.GetPlaylist().GetPlaylistId());

      switch (playlist) {
      case PlaylistIds::Training:     // freeplay
      case PlaylistIds::Workshop:     // workshop
      case PlaylistIds::UGCTraining:  // custom training
            // prevents infinite loop of setValue && OnValueChanged
            if (last_set_through_game) { cvar.setValue(training_game_speed); }
      }
}

void FixTrainingGameSpeed::disable_plugin() {
      HookedEvents::RemoveAllHooks();
      if (CVarWrapper ssgcvar = cvarManager->getCvar("sv_soccar_gamespeed"); ssgcvar) {
            ssgcvar.removeOnValueChanged();
      }
}

void FixTrainingGameSpeed::onUnload() {
      // destroy things
      // cvarManager->getCvar("sv_soccar_gamespeed").removeOnValueChanged(); I don't think this is necessary 🤔
}

void FixTrainingGameSpeed::RenderSettings() {
      // for imgui plugin window
      static bool penabled = CVarManager::instance().get_cvar_enabled().getBoolValue();
      if (ImGui::Checkbox("Enable Plugin", &penabled)) {
            CVarManager::instance().get_cvar_enabled().setValue(penabled);
      }

      ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.0f, 0.2f, 0.8f, 1.0f));
      if (ImGui::CollapsingHeader("INFORMATION")) {
            // SOME TEXT EXPLAINING SOME QUESTIONS
            static const float INDENT_OFFSET = 40.0f;

            // Question 1
            ImGui::Indent(INDENT_OFFSET);

            ImGui::TextUnformatted("HOW DOES THIS WORK?");
            AddUnderline(col_white);

            ImGui::Unindent(INDENT_OFFSET);

            ImGui::TextWrapped(
                  "Fixes your game speed setting in BakkesMod while in a training game mode to reflect what you have set in game.");
            ImGui::TextWrapped(
                  "If you change the training game speed through BM, you'll see it when you go to the settings.");
            ImGui::TextWrapped(
                  "If you change the training game speed in the game's menu, you'll see it reflected in BM.");
            ImGui::NewLine();
            ImGui::TextWrapped(
                  "BM has a problem where it aggressively sets the game speed. This means that in training modes, when you set the game speed through the game's menus, BM will override the setting after certain things like a goal replay. This plugin manages that game speed setting alongside your in-game setting.");

            ImGui::NewLine();

            // Question 2
            ImGui::Indent(INDENT_OFFSET);

            ImGui::TextUnformatted("WHAT IF I CRASH OR HAVE A PROBLEM?");
            AddUnderline(col_white);
            ImGui::TextUnformatted("WHAT IF I HAVE A SUGGESTION?");
            AddUnderline(col_white);
            ImGui::TextUnformatted("WHAT IF I NEED TO INFORM YOU OF A CORRECTION?");
            AddUnderline(col_white);

            ImGui::Unindent(INDENT_OFFSET);

            ImGui::TextUnformatted("Raise an issue on the github page: ");
            TextURL("HERE!", "https://github.com/mgavin/FixTrainingGameSpeed/issues", true, true);
            ImGui::TextUnformatted("    Thanks!");
      }
      ImGui::PopStyleColor();
}

/**
 * \brief  "SetImGuiContext happens when the plugin's ImGui is initialized."
 * https://wiki.bakkesplugins.com/imgui/custom_fonts/
 *
 * also:
 * "Don't call this yourself, BM will call this function with a pointer
 * to the current ImGui context" -- pluginsettingswindow.h
 * ...
 *
 * \param ctx AFAIK The pointer to the ImGui context
 */
void FixTrainingGameSpeed::SetImGuiContext(uintptr_t ctx) {
      ImGui::SetCurrentContext(reinterpret_cast<ImGuiContext *>(ctx));
}

std::string FixTrainingGameSpeed::GetPluginName() {
      return "FixTrainingGameSpeed";
}

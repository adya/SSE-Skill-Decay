#include "MCPMenu.h"
#include "DecayTracker.h"
#include "UserSettings.h"

#include <SKSEMCP/SKSEMenuFramework.hpp>

namespace Decay::Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		constexpr ImVec4 WARNING_COLOR{ 1.0f, 0.75f, 0.2f, 1.0f };
		constexpr float  ITEM_WIDTH = 160.0f;

		/// Value of the widget that is being edited. Settings are only saved once editing is finished.
		struct PendingEdit
		{
			std::string          id;
			std::array<float, 4> floats{};
			int                  integer = 0;
		};

		PendingEdit g_pending;
		bool        g_showDiscardConfirmation = false;

		void Reload()
		{
			g_pending = {};
			DecayTracker::GetInstance().LoadSettings();
		}

		template <typename T>
		void Save(const std::string& section, const char* key, const T& value)
		{
			UserSettings::Set(section, key, value);
			Reload();
		}

		void Tooltip(const char* text)
		{
			if (IsItemHovered()) {
				BeginTooltip();
				PushTextWrapPos(GetFontSize() * 35.0f);
				TextUnformatted(text);
				PopTextWrapPos();
				EndTooltip();
			}
		}

		/// The "[skillId]" section that also applies to the skill of a "groupId:skillId" section.
		/// As when settings are loaded, only the first skill with some ID has one.
		std::optional<std::string> GetShortSection(const std::string& section)
		{
			if (section.find(':') == std::string::npos)
				return std::nullopt;

			const auto key = CustomSkillKey::FromName(section);
			if (DecayTracker::GetInstance().FindFirstSkillKey(key.id) == key)
				return key.id;
			return std::nullopt;
		}

		/// Label of the setting with tooltip, followed by the notes about where the value comes from.
		void Footer(const std::string& section, const char* key, const char* label, const char* tooltip)
		{
			SameLine();
			TextUnformatted(label);
			Tooltip(tooltip);

			const auto shortSection = GetShortSection(section);
			if (UserSettings::Has(section, key) || (shortSection && UserSettings::Has(*shortSection, key))) {
				SameLine();
				if (SmallButton("Reset")) {
					UserSettings::Remove(section, key);
					if (shortSection) {
						UserSettings::Remove(*shortSection, key);
					}
					Reload();
				}
				Tooltip("Removes the change made in this menu, restoring the value from other INIs or the default.");
			}

			if (DecayTracker::GetInstance().IsForced(key)) {
				SameLine();
				TextColored(WARNING_COLOR, "%s", "(forced by [All])");
				Tooltip("An INI sets this option in its [All] section, which overrides any value chosen here.");
			}
		}

		bool FloatInput(const std::string& id, float& value)
		{
			float edited = g_pending.id == id ? g_pending.floats[0] : value;
			SetNextItemWidth(ITEM_WIDTH);
			if (InputFloat("##value", &edited, 0.0f, 0.0f, "%.3f")) {
				g_pending = { id, { edited } };
			}
			if (IsItemDeactivatedAfterEdit()) {
				value = edited;
				return true;
			}
			return false;
		}

		bool IntInput(const std::string& id, int& value)
		{
			int edited = g_pending.id == id ? g_pending.integer : value;
			SetNextItemWidth(ITEM_WIDTH);
			if (InputInt("##value", &edited, 0, 0)) {
				g_pending = { id, {}, edited };
			}
			if (IsItemDeactivatedAfterEdit()) {
				value = edited;
				return true;
			}
			return false;
		}

		void FloatSetting(const std::string& section, const char* key, const char* label, float value, float minimum, const char* tooltip)
		{
			PushID(key);
			if (FloatInput(section + key, value)) {
				Save(section, key, static_cast<double>(std::max(minimum, value)));
			}
			Footer(section, key, label, tooltip);
			PopID();
		}

		void IntSetting(const std::string& section, const char* key, const char* label, int value, const char* tooltip)
		{
			PushID(key);
			if (IntInput(section + key, value)) {
				Save(section, key, static_cast<long>(value));
			}
			Footer(section, key, label, tooltip);
			PopID();
		}

		/// A float setting where negative values (including -0) mean automatic.
		void AutoFloatSetting(const std::string& section, const char* key, const char* label, float value, float manualDefault, const char* tooltip)
		{
			PushID(key);
			const bool wasAuto = std::signbit(value);
			bool       isAuto = wasAuto;
			if (Checkbox("Auto##auto", &isAuto)) {
				Save(section, key, static_cast<double>(isAuto ? -1.0f : manualDefault));
			}
			SameLine();
			BeginDisabled(wasAuto);
			float shown = wasAuto ? manualDefault : value;
			if (FloatInput(section + key, shown)) {
				Save(section, key, static_cast<double>(std::max(0.0f, shown)));
			}
			EndDisabled();
			Footer(section, key, label, tooltip);
			PopID();
		}

		/// An integer setting where a special value means automatic.
		void AutoIntSetting(const std::string& section, const char* key, const char* label, int value, bool wasAuto, int autoValue, int manualDefault, const char* tooltip)
		{
			PushID(key);
			bool isAuto = wasAuto;
			if (Checkbox("Auto##auto", &isAuto)) {
				Save(section, key, static_cast<long>(isAuto ? autoValue : manualDefault));
			}
			SameLine();
			BeginDisabled(wasAuto);
			int shown = wasAuto ? manualDefault : value;
			if (IntInput(section + key, shown)) {
				Save(section, key, static_cast<long>(shown));
			}
			EndDisabled();
			Footer(section, key, label, tooltip);
			PopID();
		}

		void BoolSetting(const std::string& section, const char* key, const char* label, bool value, const char* tooltip)
		{
			PushID(key);
			if (Checkbox("##value", &value)) {
				Save(section, key, value);
			}
			Footer(section, key, label, tooltip);
			PopID();
		}

		void DifficultySetting(const std::string& section, int value)
		{
			static constexpr const char* names[] = { "Auto", "Novice", "Apprentice", "Adept", "Expert", "Master", "Legendary" };
			constexpr const char*        key = "iDifficulty";

			PushID(key);
			int selected = std::clamp(value + 1, 0, 6);
			SetNextItemWidth(ITEM_WIDTH);
			if (Combo("##value", &selected, names, static_cast<int>(std::size(names)))) {
				Save(section, key, static_cast<long>(selected - 1));
			}
			Footer(section, key, "Difficulty", "Difficulty used to scale decay. Auto follows the game's difficulty setting.");
			PopID();
		}

		void ColorSetting(const std::string& section, const char* key, const char* label, const RE::GColor& color, const char* tooltip)
		{
			PushID(key);
			const auto&                channels = color.colorData.channels;
			const std::array<float, 4> value{ channels.red / 255.0f, channels.green / 255.0f, channels.blue / 255.0f, channels.alpha / 255.0f };

			const auto id = section + key;
			auto       edited = g_pending.id == id ? g_pending.floats : value;
			// Only a color swatch that opens the picker, without numeric fields next to it.
			if (ColorEdit4("##value", edited.data(), ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar)) {
				g_pending = { id, edited };
			}
			if (IsItemDeactivatedAfterEdit()) {
				const auto toByte = [](float channel) { return static_cast<int>(std::clamp(channel, 0.0f, 1.0f) * 255.0f + 0.5f); };
				Save(section, key, std::format("{},{},{},{}", toByte(edited[0]), toByte(edited[1]), toByte(edited[2]), toByte(edited[3])));
			}
			Footer(section, key, label, tooltip);
			PopID();
		}

		/// Draws all decay options that can be set in the section.
		/// The config is taken by value, because saving any option reloads the configs while they are being drawn.
		void DecaySettings(const std::string& section, const DecayConfig config)
		{
			PushID(section.c_str());

			SeparatorText("Timing");
			AutoFloatSetting(section, "fDecayGracePeriod", "Grace period (hours)", config.gracePeriod, 24.0f,
				"In-game hours without practice before a skill starts decaying. Auto scales with skill level, difficulty and legendary level.");
			FloatSetting(section, "fDecayInterval", "Decay interval (hours)", config.interval, 0.1f,
				"In-game hours it takes to fully decay XP of one decay step.");
			BoolSetting(section, "bScaleWithTimescale", "Scale with timescale", config.scaleWithTimescale,
				"Scales grace period and decay interval by (timescale / 20), so timing feels the same in real time.");
			FloatSetting(section, "fMinDaysPerLevel", "Min days per level", config.minDaysPerLevel, 0.0f,
				"The fastest a skill can lose one level.");
			FloatSetting(section, "fMaxDaysPerLevel", "Max days per level", config.maxDaysPerLevel, 0.0f,
				"The slowest a skill can lose one level.");

			SeparatorText("Strength");
			DifficultySetting(section, config.difficultyOverride);
			AutoFloatSetting(section, "fDecayXPDifficultyMult", "Difficulty multiplier", config.difficultyMult, 1.0f,
				"Multiplier of decayed XP. 0 disables decay. Auto scales with difficulty.");
			FloatSetting(section, "fDecayXPDamping", "Damping", config.damping, 0.01f,
				"Divides decayed XP. Above 1 slows decay down, below 1 speeds it up.");
			FloatSetting(section, "fLegendarySkillXPDamping", "Legendary damping", config.legendarySkillDamping, 1.0f,
				"1.15 means every legendary level adds 15% to damping and grace period.");

			SeparatorText("Levels");
			AutoIntSetting(section, "iDecayLevelCap", "Level cap", config.levelCap, config.levelCap == INT_MAX, INT_MAX, -20,
				"Lowest level a skill can decay to. Positive: absolute level. Negative: levels below the highest reached. 0: current level. Auto scales with difficulty.");
			AutoIntSetting(section, "iBaselineLevelOffset", "Racial baseline offset", config.baselineLevelOffset, config.baselineLevelOffset < 0, -1, 0,
				"Racial bonus used in decay XP calculation. 0 ignores it. Auto takes it from the player's race.");
			IntSetting(section, "iDecayLevelOffset", "Extra level offset", config.levelOffset,
				"Lowers the level that decay XP is calculated from. Larger values slow decay down.");

			SeparatorText("Skills Menu colors");
			ColorSetting(section, "cDecayTint", "Decaying tint", config.decayTint,
				"Tint of a decaying skill's progress bar. Zero alpha disables it.");
			ColorSetting(section, "cTint", "Normal tint", config.normalTint,
				"Tint of a progress bar of a skill that isn't decaying. Zero alpha disables it.");

			PopID();
		}

		/// Drops an unfinished edit left from the previous time the menu was open.
		void ResetPendingOnAppearing()
		{
			if (IsWindowAppearing()) {
				g_pending = {};
			}
		}

		void __stdcall RenderGeneral()
		{
			ResetPendingOnAppearing();

			const auto& tracker = DecayTracker::GetInstance();

			FloatSetting("", "fTrackingRate", "Tracking rate (hours)", tracker.GetTrackingRate(), 0.001f,
				"In-game hours between skill usage checks. 0.016 is about one in-game minute.");
			BoolSetting("", "bLogSkillUsage", "Log skill usage", tracker.LogSkillUsage(),
				"Writes detailed usage and decay info to the log on every check.");
			BoolSetting("", "bLogStatsMenuTree", "Log Skills Menu tree", tracker.LogStatsMenuTree(),
				"Dumps the Skills Menu object tree to the log, to debug UI tinting.");

			Spacing();
			Separator();
			Spacing();

			if (Button("Reload INIs")) {
				Reload();
			}
			Tooltip("Reads all Skill Decay INIs again.");

			SameLine();
			if (Button("Discard menu changes")) {
				g_showDiscardConfirmation = true;
			}
			Tooltip("Deletes SkillDecay_Menu.ini, which holds everything changed in this menu.");

			if (g_showDiscardConfirmation) {
				OpenPopup("Discard menu changes?");
				g_showDiscardConfirmation = false;
			}

			if (BeginPopupModal("Discard menu changes?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
				TextUnformatted("All settings changed in this menu will be lost. Other INIs are not affected.");
				Spacing();
				if (Button("Discard")) {
					UserSettings::Clear();
					Reload();
					CloseCurrentPopup();
				}
				SameLine();
				if (Button("Cancel")) {
					CloseCurrentPopup();
				}
				EndPopup();
			}
		}

		void __stdcall RenderAllSkills()
		{
			ResetPendingOnAppearing();

			TextWrapped("%s", "Defaults for every skill. A value set for an individual skill takes priority over these. Smithing, Pickpocket, Lockpicking, Sneak and Enchanting have higher built-in damping, which changing Damping here replaces.");
			DecaySettings("", DecayTracker::GetInstance().GetDefaultConfig());
		}

		void __stdcall RenderPerSkill()
		{
			ResetPendingOnAppearing();

			const auto& tracker = DecayTracker::GetInstance();

			std::vector<std::string> skills(std::begin(PlayerSkillData::DEFAULT_SKILL_NAMES), std::begin(PlayerSkillData::DEFAULT_SKILL_NAMES) + Skill::kTotal);
			for (const auto& skillId : tracker.GetCustomSkillNames()) {
				skills.push_back(skillId);
			}

			static std::string selected = skills.front();
			if (std::ranges::find(skills, selected) == skills.end()) {
				selected = skills.front();
			}

			SetNextItemWidth(ITEM_WIDTH * 1.5f);
			if (BeginCombo("Skill", selected.c_str())) {
				for (const auto& skillId : skills) {
					if (Selectable(skillId.c_str(), skillId == selected)) {
						selected = skillId;
						g_pending = {};
					}
				}
				EndCombo();
			}

			if (const auto config = tracker.GetSkillConfig(selected)) {
				DecaySettings(selected, *config);
			} else {
				TextDisabled("%s", "Settings of this skill are not loaded yet. Use Reload INIs on the General page.");
			}
		}

		void StatusRow(const std::string& name, SkillUsage& usage)
		{
			const auto skill = usage.GetSkill();
			if (!skill) {
				return;
			}

			PushID(name.c_str());
			TableNextRow();
			TableNextColumn();
			TextUnformatted(name.c_str());
			TableNextColumn();
			Text("%d", skill->GetLevel());
			TableNextColumn();
			Text("%.1f / %.1f", skill->GetXP(), skill->GetLevelThreshold());
			TableNextColumn();
			Text("%d", usage.GetDecayCapLevel());
			TableNextColumn();
			if (!usage.IsInitialized()) {
				TextDisabled("%s", "Not tracked yet");
			} else if (usage.IsDecaying()) {
				TextColored(WARNING_COLOR, "%s", "Decaying");
			} else {
				TextUnformatted("Not decaying");
			}
			TableNextColumn();
			if (SmallButton("Reset decay")) {
				usage.ResetDecay();
			}
			Tooltip("Stops the decay and restarts the grace period of this skill.");
			PopID();
		}

		void __stdcall RenderStatus()
		{
			const auto ui = RE::UI::GetSingleton();
			const auto player = Player;
			if (!ui || ui->IsMenuOpen(RE::MainMenu::MENU_NAME) || !player || !player->Is3DLoaded()) {
				TextDisabled("%s", "Load a game to see the state of your skills.");
				return;
			}

			if (!BeginTable("Skills", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
				return;
			}

			TableSetupColumn("Skill");
			TableSetupColumn("Level");
			TableSetupColumn("XP");
			TableSetupColumn("Decay cap");
			TableSetupColumn("State");
			TableSetupColumn("##actions");
			TableHeadersRow();

			auto& tracker = DecayTracker::GetInstance();
			for (int i = 0; i < Skill::kTotal; ++i) {
				StatusRow(PlayerSkillData::DEFAULT_SKILL_NAMES[i], tracker[static_cast<Skill>(i)]);
			}
			for (const auto& [key, skillData] : tracker.GetCustomSkills()) {
				if (const auto usage = tracker.GetCustomSkillUsage(key)) {
					StatusRow(key.GetName(), *usage);
				}
			}

			EndTable();
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::info("SKSE Menu Framework is not installed. In-game settings menu is not available.");
			return;
		}

		SKSEMenuFramework::SetSection("Skill Decay");
		SKSEMenuFramework::AddSectionItem("General", RenderGeneral);
		SKSEMenuFramework::AddSectionItem("All skills", RenderAllSkills);
		SKSEMenuFramework::AddSectionItem("Per skill", RenderPerSkill);
		SKSEMenuFramework::AddSectionItem("Status", RenderStatus);

		logger::info("Registered in-game settings menu.");
	}
}

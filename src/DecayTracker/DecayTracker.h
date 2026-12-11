#pragma once
#include "CustomSkillData.h"
#include "CustomSkillKey.h"
#include "PlayerSkillData.h"
#include "SkillUsage.h"
#include "TintPath.h"

namespace Decay
{
	class DecayTracker : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		static DecayTracker& GetInstance()
		{
			static DecayTracker instance;
			return instance;
		}
		static void Register();

		SkillUsage&       operator[](Skill skill) { return skillUsages[skill]; }
		SkillUsage const& operator[](Skill skill) const { return skillUsages[skill]; }

		void AdvanceTime(RE::Calendar* calendar);
		void LoadSettings();
		void LoadDefaultSkills();

		void ApplyTint(RE::GFxMovieView*, const std::vector<RE::ActorValue>& skillGroup) const;

		/// Logs the group and skills of the open skills menu.
		void LogSkillsMenu(const std::vector<RE::ActorValue>& skillGroup) const;

		/// Adds a skill received from Custom Skills Framework. The key must not be in use.
		void AddCustomSkill(
			const CustomSkillKey&      key,
			RE::ActorValue             av,
			RE::ActorValueInfo*        avi,
			RE::TESGlobal*             levelGlobal,
			RE::TESGlobal*             xpGlobal,
			RE::TESGlobal*             legendaryGlobal,
			std::map<RE::FormID, int>& raceBonuses) noexcept;

		void DetachCustomSkills() noexcept;

		/// Forgets usage of the detached skills that weren't registered again and applies settings to the registered ones.
		void FinishCustomSkillsReload();

		const std::map<CustomSkillKey, CustomSkillData*>& GetCustomSkills() const noexcept { return customSkills; }

		/// Key of the first registered skill with this ID. This is the skill that "[skillId]" INI sections
		/// and names without a group refer to.
		std::optional<CustomSkillKey> FindFirstSkillKey(std::string_view skillId) const;

		/// Key of a registered skill by its name, which is either "skillId" or "groupId:skillId".
		std::optional<CustomSkillKey> FindSkillKeyByName(std::string_view name) const;

		std::vector<std::string> GetCustomSkillNames() const;

		SkillUsage* GetCustomSkillUsage(const CustomSkillKey& key) noexcept;

		bool  LogStatsMenuTree() const noexcept { return logStatsMenuTree; }
		bool  LogSkillUsage() const noexcept { return logSkillUsage; }
		float GetTrackingRate() const noexcept { return trackingRate; }

		/// Options applied to every skill before its own section and [All].
		const DecayConfig& GetDefaultConfig() const noexcept { return defaultOptions; }

		/// Effective options of a default or custom skill. nullptr if not loaded.
		const DecayConfig* GetSkillConfig(const std::string& name) const noexcept;

		/// Usage of a default or custom skill, matched ignoring case. nullptr if the skill isn't tracked.
		const SkillUsage* FindSkillUsage(std::string_view skillId) const noexcept;

		/// Checks whether any INI sets the key in its [All] section.
		bool IsForced(const char* key) const noexcept { return forcedKeys.contains(key); }

	protected:
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

	private:
		/// Hours between SkillUsage updates.
		static constexpr float DEFAULT_TRACKING_RATE = 0.016f;  // once every in-game minute by default

		/// Skill progress bars of the vanilla Skills Menu.
		static constexpr const char* DEFAULT_TINT_PATHS =
			"_root.StatsMenuBaseInstance.AnimatingSkillTextInstance.SkillText{n}.ShortBar.#0, "
			"_root.StatsMenuBaseInstance.AnimatingSkillTextInstance.SkillText{n}.ShortBar.#2";

		std::vector<TintPath> tintPaths{};

		float trackingRate = DEFAULT_TRACKING_RATE;
		bool  logSkillUsage = false;
		bool  logStatsMenuTree = false;
		float lastDaysPassed = 0;
		bool  initialized = false;

		DecayConfig                        defaultOptions{};
		std::set<std::string, std::less<>> forcedKeys{};

		DecayConfig      skillConfigs[Skill::kTotal];
		SkillUsage       skillUsages[Skill::kTotal];
		PlayerSkillData* defaultSkills[Skill::kTotal];

		std::map<CustomSkillKey, DecayConfig>      customSkillConfigs{};
		std::map<CustomSkillKey, SkillUsage>       customSkillUsages{};
		std::map<CustomSkillKey, CustomSkillData*> customSkills{};

		/// Data of detached skills. Their usages point to it until the reload is finished.
		std::vector<std::unique_ptr<CustomSkillData>> detachedSkills{};

		void UpdateSkillUsage(RE::Calendar*);

		/// Reloads race bonuses for the Player.
		void ApplyPlayerRace();

		static void Load(SKSE::SerializationInterface*);
		static void Save(SKSE::SerializationInterface*);
		static void Revert(SKSE::SerializationInterface*);
	};
}

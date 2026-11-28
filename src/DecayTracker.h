#pragma once
#include "CustomSkillData.h"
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

		void RegisterCustomSkill(
			const std::string&         skillId,
			RE::ActorValue             av,
			RE::ActorValueInfo*        avi,
			RE::TESGlobal*             levelGlobal,
			RE::TESGlobal*             xpGlobal,
			bool                       xpNormalized,
			RE::TESGlobal*             legendaryGlobal,
			std::map<RE::FormID, int>& raceBonuses) noexcept;

		void        UnregisterCustomSkill(const std::string& skillId) noexcept;
		bool        IsCustomSkillRegistered(const std::string& skillId) const noexcept;
		SkillUsage* GetCustomSkillUsage(const std::string& skillId) noexcept;

		bool  LogStatsMenuTree() const noexcept { return logStatsMenuTree; }
		bool  LogSkillUsage() const noexcept { return logSkillUsage; }
		float GetTrackingRate() const noexcept { return trackingRate; }

		/// Options applied to every skill before its own section and [All].
		const DecayConfig& GetDefaultConfig() const noexcept { return defaultOptions; }

		/// Effective options of a default or custom skill. nullptr if not loaded.
		const DecayConfig* GetSkillConfig(const std::string& skillId) const noexcept;

		std::vector<std::string> GetCustomSkillIds() const;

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

		std::map<std::string, DecayConfig>      customSkillConfigs{};
		std::map<std::string, SkillUsage>       customSkillUsages{};
		std::map<std::string, CustomSkillData*> customSkills{};

		void UpdateSkillUsage(RE::Calendar*);

		static void Load(SKSE::SerializationInterface*);
		static void Save(SKSE::SerializationInterface*);
		static void Revert(SKSE::SerializationInterface*);
	};
}

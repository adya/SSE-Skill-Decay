#include "DecayTracker.h"

namespace Decay
{
	namespace
	{
		/// Mark of the update in the usage log.
		const char* GetMark(SkillUsage::State state)
		{
			switch (state) {
			case SkillUsage::State::kUsed:
				return "↑";
			case SkillUsage::State::kDecayed:
				return "↓";
			default:
				return "-";
			}
		}
	}

	void DecayTracker::AdvanceTime(RE::Calendar* calendar)
	{
		if (!initialized)
			return;

		float daysPassed = calendar->GetDaysPassed();
		float hoursPassed = (daysPassed - lastDaysPassed) * 24.0;

		if (hoursPassed > trackingRate) {
			lastDaysPassed = daysPassed;
			UpdateSkillUsage(calendar);
		}
	}

	void DecayTracker::UpdateSkillUsage(RE::Calendar* calendar)
	{
		const std::string timestamp = std::format("{} {:.0f}:{}", calendar->GetDayName(), calendar->GetHour(), calendar->GetMinutes());

		if (logSkillUsage) {
			logger::info("{:*^65}", " Skill Data ");
			logger::info("[{:^13}] {} | {:^16} | {:^11} | {:^9} | {:^8}", timestamp, "D", "Skill", "Level [Cap]", "Threshold", "XP");
		}

		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			auto&      usage = skillUsages[skill];
			const auto state = usage.Update(calendar);

			if (logSkillUsage) {
				std::string levelInfo = std::format("{:^3}[{:^2}]", usage.GetSkill()->GetLevel(), usage.GetDecayCapLevel());
				logger::info("[{:^13}] {} | {:^16} | {:^11} | {:^9.2f} | {:^8.2f}", timestamp, GetMark(state), SkillName(skill), levelInfo, usage.GetSkill()->GetLevelThreshold(), usage.GetSkill()->GetXP());
			}
		}

		if (!customSkillUsages.empty() && logSkillUsage) {
			logger::info("[{:^13}] - | {:-^16} | {:-^11} | {:-^9} | {:-^8}",
				timestamp, "", "", "", "");
		}

		for (auto& [key, usage] : customSkillUsages) {
			const auto state = usage.Update(calendar);

			if (logSkillUsage) {
				std::string levelInfo = std::format("{:^3}[{:^2}]", usage.GetSkill()->GetLevel(), usage.GetDecayCapLevel());
				logger::info("[{:^13}] {} | {:^16} | {:^11} | {:^9.2f} | {:^8.2f}", timestamp, GetMark(state), key.id, levelInfo, usage.GetSkill()->GetLevelThreshold(), usage.GetSkill()->GetXP());
			}
		}

		if (logSkillUsage) {
			logger::info("");
		}
	}

	void DecayTracker::ApplyPlayerRace()
	{
		const bool hasRace = Player && Player->GetRace();

		// Init restores the configured baseline offset, so that it is calculated again for the current race.
		const auto apply = [hasRace](SkillUsage& usage, BaseSkillData* skillData, const DecayConfig& config) {
			if (hasRace) {
				skillData->UpdateRaceBonus();
			}
			usage.Init(skillData, config);
			usage.UpdateBaselineLevel();
		};

		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			apply(skillUsages[skill], defaultSkills[skill], skillConfigs[skill]);
		}
		for (const auto& [key, skillData] : customSkills) {
			apply(customSkillUsages[key], skillData, customSkillConfigs[key]);
		}
	}

	RE::BSEventNotifyControl DecayTracker::ProcessEvent(const RE::MenuOpenCloseEvent* event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
	{
		if (event->menuName == RE::RaceSexMenu::MENU_NAME && !event->opening) {
			ApplyPlayerRace();
		}

		return RE::BSEventNotifyControl::kContinue;
	}
}

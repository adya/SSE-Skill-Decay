#include "DecayTracker.h"

namespace Decay
{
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
			auto& usage = skillUsages[skill];

			std::string decayStatus = "-";

			if (!usage.IsInitialized() || usage.WasUsed()) {
				usage.SetUsed(calendar);
				decayStatus = "↑";
			} else if (usage.IsDecaying()) {
				usage.Decay(calendar);
				decayStatus = "↓";
			} else if (usage.IsStale(calendar)) {
				usage.MarkDecaying(calendar);
				decayStatus = "-";
			}
			if (logSkillUsage) {
				std::string levelInfo = std::format("{:^3}[{:^2}]", usage.GetSkill()->GetLevel(), usage.GetDecayCapLevel());
				logger::info("[{:^13}] {} | {:^16} | {:^11} | {:^9.2f} | {:^8.2f}", timestamp, decayStatus, SkillName(skill), levelInfo, usage.GetSkill()->GetLevelThreshold(), usage.GetSkill()->GetXP());
			}
		}

		if (!customSkillUsages.empty() && logSkillUsage) {
			logger::info("[{:^13}] - | {:-^16} | {:-^11} | {:-^9} | {:-^8}",
				timestamp, "", "", "", "");
		}

		for (auto& [key, usage] : customSkillUsages) {
			std::string decayStatus = "-";
			if (!usage.IsInitialized() || usage.WasUsed()) {
				usage.SetUsed(calendar);
				decayStatus = "↑";
			} else if (usage.IsDecaying()) {
				usage.Decay(calendar);
				decayStatus = "↓";
			} else if (usage.IsStale(calendar)) {
				usage.MarkDecaying(calendar);
				decayStatus = "-";
			}
			if (logSkillUsage) {
				std::string levelInfo = std::format("{:^3}[{:^2}]", usage.GetSkill()->GetLevel(), usage.GetDecayCapLevel());
				logger::info("[{:^13}] {} | {:^16} | {:^11} | {:^9.2f} | {:^8.2f}", timestamp, decayStatus, key.GetName(), levelInfo, usage.GetSkill()->GetLevelThreshold(), usage.GetSkill()->GetXP());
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

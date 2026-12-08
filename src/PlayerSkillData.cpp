#include "PlayerSkillData.h"
#include "CLIBUtil/string.hpp"

namespace Decay
{
	bool PlayerSkillData::IsDefaultSkill(std::string_view skillId) noexcept
	{
		return std::ranges::any_of(DEFAULT_SKILL_NAMES, [&](const char* name) {
			return clib_util::string::iequals(name, skillId);
		});
	}

	PlayerSkillData::PlayerSkillData(Skill skill) :
		skill(skill),
		avi(RE::ActorValueList::GetActorValueInfo(AV(skill)))
	{}

	std::string_view PlayerSkillData::GetName() const noexcept
	{
		return SkillName(skill);
	}

	int PlayerSkillData::GetLevel() const noexcept
	{
		return Player->AsActorValueOwner()->GetBaseActorValue(AV(skill));
	}

	float PlayerSkillData::GetLevelThreshold() const noexcept
	{
		return GetPlayerSkills()->data->skills[skill].levelThreshold;
	}

	float PlayerSkillData::GetXP() const noexcept
	{
		return GetPlayerSkills()->data->skills[skill].xp;
	}

	void PlayerSkillData::SetXP(float xp) noexcept
	{
		GetPlayerSkills()->data->skills[skill].xp = xp;
	}

	void PlayerSkillData::UpdateRaceBonus() noexcept
	{
		raceBonus = 0;
		for (const auto& boost : Player->GetRace()->data.skillBoosts) {
			const auto skillIndex = boost.skill.underlying() - 6;
			if (skillIndex >= 0 && skillIndex < Skill::kTotal) {
				if (static_cast<Skill>(skillIndex) == skill) {
					raceBonus = boost.bonus;
					return;
				}
			}
		}
	}

	int PlayerSkillData::GetLegendaryLevel() const noexcept
	{
		return GetPlayerSkills()->data->legendaryLevels[skill];
	}

	void PlayerSkillData::ModLevel(int mod) noexcept
	{
		auto& skillData = GetPlayerSkills()->data->skills[skill];
		auto  level = GetLevel();

		Player->AsActorValueOwner()->ModBaseActorValue(AV(skill), mod);
		// skillData.level is only updated after player confirms level up (in Skills Menu).
		// Before that, skillData.level will remain at the last confirmed level, even if GetBaseAV's level is further.
		if (level == skillData.level) {
			skillData.level += mod;
		}
		// The game doesn't recalculate the threshold when the level is changed this way.
		// It's the XP needed to finish the current level, hence the next one is passed.
		skillData.levelThreshold = CalculateLevelThresholdXP(GetLevel() + 1);
	}

	RE::ActorValueInfo* PlayerSkillData::GetAVInfo() const noexcept
	{
		return avi;
	}
}

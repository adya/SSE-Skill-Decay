#pragma once

#include "BaseSkillData.h"

namespace Decay
{
	struct PlayerSkillData : BaseSkillData
	{
		constexpr static const char* DEFAULT_SKILL_NAMES[] = {
			"OneHanded", "TwoHanded", "Archery", "Block", "Smithing",
			"HeavyArmor", "LightArmor", "Pickpocket", "Lockpicking",
			"Sneak", "Alchemy", "Speech", "Alteration", "Conjuration",
			"Destruction", "Illusion", "Restoration", "Enchanting",
			"VampirePerks", "WerewolfPerks"  // Even though Vampire and Werewolf skills are not decayable, we still consider them default skills.
		};

		/// Compares case-insensitively, the same way skill IDs and INI sections are matched.
		static bool IsDefaultSkill(std::string_view skillId) noexcept;

		Skill               skill;
		RE::ActorValueInfo* avi;

		PlayerSkillData() = delete;
		PlayerSkillData(Skill);

		std::string_view    GetName() const noexcept override;
		int                 GetLevel() const noexcept override;
		float               GetLevelThreshold() const noexcept override;
		float               GetXP() const noexcept override;
		void                SetXP(float xp) noexcept override;
		void                UpdateRaceBonus() noexcept override;
		int                 GetLegendaryLevel() const noexcept override;
		void                ModLevel(int mod) noexcept override;
		RE::ActorValueInfo* GetAVInfo() const noexcept override;
	};
}

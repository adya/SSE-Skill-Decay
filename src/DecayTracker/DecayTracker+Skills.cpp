#include "DecayTracker.h"
#include "CLIBUtil/string.hpp"

namespace Decay
{
	void DecayTracker::LoadDefaultSkills()
	{
		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			defaultSkills[skill] = new PlayerSkillData(skill);
		}
	}

	const DecayConfig* DecayTracker::GetSkillConfig(const std::string& name) const noexcept
	{
		if (!initialized)
			return nullptr;

		for (int i = 0; i < Skill::kTotal; ++i) {
			if (clib_util::string::iequals(name, PlayerSkillData::DEFAULT_SKILL_NAMES[i])) {
				return &skillConfigs[i];
			}
		}

		if (const auto key = FindSkillKeyByName(name)) {
			const auto it = customSkillConfigs.find(*key);
			return it != customSkillConfigs.end() ? &it->second : nullptr;
		}
		return nullptr;
	}

	const SkillUsage* DecayTracker::FindSkillUsage(std::string_view skillId) const noexcept
	{
		for (int i = 0; i < Skill::kTotal; ++i) {
			if (clib_util::string::iequals(skillId, PlayerSkillData::DEFAULT_SKILL_NAMES[i])) {
				return skillUsages[i].GetSkill() ? &skillUsages[i] : nullptr;
			}
		}
		for (const auto& [key, usage] : customSkillUsages) {
			if (clib_util::string::iequals(skillId, key.id)) {
				return usage.GetSkill() ? &usage : nullptr;
			}
		}
		return nullptr;
	}

	SkillUsage* DecayTracker::GetCustomSkillUsage(const CustomSkillKey& key) noexcept
	{
		const auto it = customSkillUsages.find(key);
		return it != customSkillUsages.end() ? &it->second : nullptr;
	}

	std::optional<CustomSkillKey> DecayTracker::FindFirstSkillKey(std::string_view skillId) const
	{
		for (const auto& [key, skillData] : customSkills) {
			if (clib_util::string::iequals(skillId, key.id)) {
				return key;
			}
		}
		return std::nullopt;
	}

	std::optional<CustomSkillKey> DecayTracker::FindSkillKeyByName(std::string_view name) const
	{
		const auto key = CustomSkillKey::FromName(name);

		if (!key.group.empty()) {
			return customSkills.contains(key) ? std::optional(key) : std::nullopt;
		} else {
			return FindFirstSkillKey(key.id);
		}
	}

	std::vector<std::string> DecayTracker::GetCustomSkillNames() const
	{
		std::vector<std::string> names;
		for (const auto& [key, skillData] : customSkills) {
			names.push_back(key.GetName());
		}
		return names;
	}

	void DecayTracker::AddCustomSkill(const CustomSkillKey& key, RE::ActorValue av, RE::ActorValueInfo* avi, RE::TESGlobal* levelGlobal, RE::TESGlobal* xpGlobal, RE::TESGlobal* legendaryGlobal, std::map<RE::FormID, int>& raceBonuses) noexcept
	{
		assert(!PlayerSkillData::IsDefaultSkill(key.id));
		assert(!customSkills.contains(key));

		auto skill = new CustomSkillData(key.id, av, avi, levelGlobal, xpGlobal, legendaryGlobal, raceBonuses);
		skill->UpdateRaceBonus();
		customSkills[key] = skill;
	}

	void DecayTracker::DetachCustomSkills() noexcept
	{
		for (auto it = customSkills.begin(); it != customSkills.end();) {
			if (!it->first.group.empty()) {
				detachedSkills.emplace_back(it->second);
				it = customSkills.erase(it);
			} else {
				++it;
			}
		}
	}

	void DecayTracker::FinishCustomSkillsReload()
	{
		const auto isGone = [this](const auto& entry) { return !customSkills.contains(entry.first); };
		std::erase_if(customSkillUsages, isGone);
		std::erase_if(customSkillConfigs, isGone);

		// Before settings are first loaded there is nothing to update: that load will include these skills.
		if (initialized) {
			LoadSettings();
		}

		// No usage points to the old data anymore.
		detachedSkills.clear();
	}
}

#include "DecayTracker.h"
#include "CustomSkillsSupport.h"

namespace Decay
{
	void DecayTracker::LogSkillsMenu(const std::vector<RE::ActorValue>& skillGroup) const
	{
		const auto groupId = CustomSkillsSupport::GetOpenGroupID();
		const auto menu = CustomSkillsSupport::GetOpenMenuSkills();

		const auto getName = [&](RE::ActorValue av) -> std::string {
			if (menu) {
				if (const auto it = menu->find(av); it != menu->end()) {
					return it->second.decays ? it->second.key.id : it->second.key.id + " (no decay)";
				}
			}
			for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
				if (AV(skill) == av) {
					return std::string(SkillName(skill));
				}
			}
			return std::format("Actor Value {}", static_cast<int>(av));
		};

		std::string names;
		for (const auto av : skillGroup) {
			if (!names.empty())
				names += ", ";
			names += getName(av);
		}

		logger::info("Opening skills menu for '{}': {}", groupId ? groupId : "vanilla skills", names);
	}

	void DecayTracker::ApplyTint(RE::GFxMovieView* movie, const std::vector<RE::ActorValue>& skillGroup) const
	{
		if (skillGroup.empty())
			return;

		// Build AV -> SkillUsage lookup covering both default and custom skills.
		std::map<RE::ActorValue, const SkillUsage*> avToUsage;
		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			avToUsage[AV(skill)] = &skillUsages[skill];
		}
		// Actor values of custom skills repeat between menus, so they are only reliable when matched within the open one.
		const auto menu = CustomSkillsSupport::GetOpenMenuSkills();
		if (menu) {
			for (const auto& [av, skill] : *menu) {
				if (!skill.decays)
					continue;
				if (const auto usageIt = customSkillUsages.find(skill.key); usageIt != customSkillUsages.end()) {
					avToUsage[av] = &usageIt->second;
				}
			}
		} else {
			for (const auto& [key, skillData] : customSkills) {
				if (const auto usageIt = customSkillUsages.find(key); usageIt != customSkillUsages.end()) {
					avToUsage[skillData->av] = &usageIt->second;
				}
			}
		}

		// The Nth entry in skillGroup is the skill that Nth element of each tint path belongs to.
		for (std::size_t n = 0; n < skillGroup.size(); ++n) {
			RE::GColor tint{ 0, 0, 0, 0 };
			if (const auto avIt = avToUsage.find(skillGroup[n]); avIt != avToUsage.end()) {
				const auto& usage = *avIt->second;
				const auto& config = usage.GetConfig();
				tint = usage.IsDecaying() ? config.decayTint : config.normalTint;
			} else if (menu) {
				// Skills of the menu that don't decay only have the normal tint.
				if (const auto skillIt = menu->find(skillGroup[n]); skillIt != menu->end()) {
					if (const auto configIt = customSkillConfigs.find(skillIt->second.key); configIt != customSkillConfigs.end()) {
						tint = configIt->second.normalTint;
					}
				}
			}
			if (tint.colorData.channels.alpha == 0)
				continue;

			// Paths that don't exist in the installed UI are ignored.
			for (const auto& path : tintPaths) {
				path.Apply(movie, n, tint);
			}
		}
	}
}

#pragma once
#include "CustomSkillKey.h"

namespace CustomSkills
{
	struct SkillRegisteredMessage;
}

namespace Decay::CustomSkillsSupport
{
	/// A skill shown in a custom skill menu.
	struct MenuSkill
	{
		CustomSkillKey key;
		/// Whether DecayTracker decays this skill. Other skills only get the normal tint.
		bool decays = false;
	};

	using MenuSkills = std::map<RE::ActorValue, MenuSkill>;

	void Register();

	/// Group ID of the custom skill menu that is currently open, or nullptr.
	const char* GetOpenGroupID();

	/// Skills of the custom skill menu that is currently open.
	const MenuSkills* GetOpenMenuSkills();

	/// Keys of the skills of all menus.
	std::set<CustomSkillKey> GetMenuSkillKeys();
}

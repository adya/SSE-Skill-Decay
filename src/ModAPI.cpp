#include "ModAPI.h"
#include "CLIBUtil/string.hpp"
#include "API/Messages.h"
#include "CustomSkillsSupport.h"
#include "DecayTracker.h"

namespace Decay
{
	namespace
	{
		std::optional<Skill> ToSkillFromName(const char* skillId) noexcept
		{
			for (int i = 0; i < Skill::kTotal; ++i) {
				if (clib_util::string::iequals(skillId, PlayerSkillData::DEFAULT_SKILL_NAMES[i])) {
					return static_cast<Skill>(i);
				}
			}
			return std::nullopt;
		}

		/// Usage of the custom skill. Without a group, it's the first skill with this ID.
		SkillUsage* FindCustomSkillUsage(const char* groupId, const char* skillId) noexcept
		{
			auto& tracker = DecayTracker::GetInstance();
			if (groupId && *groupId)
				return tracker.GetCustomSkillUsage({ groupId, skillId });

			const auto key = tracker.FindFirstSkillKey(skillId);
			return key ? tracker.GetCustomSkillUsage(*key) : nullptr;
		}
	}

	std::optional<Skill> ToSkill(RE::ActorValue avSkill) noexcept
	{
		if (avSkill < RE::ActorValue::kOneHanded || avSkill > RE::ActorValue::kEnchanting) {
			return std::nullopt;
		}
		auto rawSkill = static_cast<RE::ActorValue>(static_cast<std::underlying_type_t<RE::ActorValue>>(avSkill) - 6);
		return static_cast<Skill>(rawSkill);
	}

	bool DecayInterface::IsDecaying(RE::ActorValue avSkill) noexcept
	{
		if (const auto skill = ToSkill(avSkill)) {
			return DecayTracker::GetInstance()[*skill].IsDecaying();
		}
		return false;
	}

	bool DecayInterface::IsDecaying(Skill skill) noexcept
	{
		return DecayTracker::GetInstance()[skill].IsDecaying();
	}

	bool DecayInterface::IsDecaying(const char* skillId) noexcept
	{
		return IsDecaying(nullptr, skillId);
	}

	bool DecayInterface::IsDecaying(const char* groupId, const char* skillId) noexcept
	{
		if (!skillId)
			return false;
		if (const auto skill = ToSkillFromName(skillId))
			return IsDecaying(*skill);
		if (const auto* usage = FindCustomSkillUsage(groupId, skillId))
			return usage->IsDecaying();
		return false;
	}

	void DecayInterface::DecaySkill(RE::ActorValue avSkill, float decayXP, bool decayLevels) noexcept
	{
		if (const auto skill = ToSkill(avSkill)) {
			DecayTracker::GetInstance()[*skill].DecaySkill(decayXP, decayLevels);
		}
	}

	void DecayInterface::DecaySkill(Skill skill, float decayXP, bool decayLevels) noexcept
	{
		DecayTracker::GetInstance()[skill].DecaySkill(decayXP, decayLevels);
	}

	void DecayInterface::DecaySkill(const char* skillId, float decayXP, bool decayLevels) noexcept
	{
		DecaySkill(nullptr, skillId, decayXP, decayLevels);
	}

	void DecayInterface::DecaySkill(const char* groupId, const char* skillId, float decayXP, bool decayLevels) noexcept
	{
		if (!skillId)
			return;
		if (const auto skill = ToSkillFromName(skillId)) {
			DecaySkill(*skill, decayXP, decayLevels);
			return;
		}
		if (auto* usage = FindCustomSkillUsage(groupId, skillId))
			usage->DecaySkill(decayXP, decayLevels);
	}

	void DecayInterface::ResetDecay(RE::ActorValue avSkill) noexcept
	{
		if (const auto skill = ToSkill(avSkill)) {
			DecayTracker::GetInstance()[*skill].ResetDecay();
		}
	}

	void DecayInterface::ResetDecay(Skill skill) noexcept
	{
		DecayTracker::GetInstance()[skill].ResetDecay();
	}

	void DecayInterface::ResetDecay(const char* skillId) noexcept
	{
		ResetDecay(nullptr, skillId);
	}

	void DecayInterface::ResetDecay(const char* groupId, const char* skillId) noexcept
	{
		if (!skillId)
			return;
		if (const auto skill = ToSkillFromName(skillId)) {
			ResetDecay(*skill);
			return;
		}
		if (auto* usage = FindCustomSkillUsage(groupId, skillId))
			usage->ResetDecay();
	}

	bool DecayInterface::RegisterCustomSkill(
		const char*                       skillId,
		RE::ActorValue,
		RE::ActorValueInfo*,
		RE::TESGlobal*,
		RE::TESGlobal*,
		bool,
		RE::TESGlobal*,
		const std::pair<RE::FormID, int>*,
		size_t) noexcept
	{
		logger::warn("Skill '{}' was not registered: registering custom skills through the Skill Decay API is no longer supported. Please update Custom Skills Framework.", skillId ? skillId : "");
		return false;
	}

	void DecayInterface::UnregisterCustomSkill(const char* skillId) noexcept
	{
		logger::warn("Skill '{}' was not unregistered: unregistering custom skills through the Skill Decay API is no longer supported. Please update Custom Skills Framework.", skillId ? skillId : "");
	}

	bool DecayInterface::IsCustomSkillRegistered(const char* skillId) noexcept
	{
		logger::warn("Skill '{}' is reported as not registered: checking custom skills through the Skill Decay API is no longer supported. Please update Custom Skills Framework.", skillId ? skillId : "");
		return false;
	}
}

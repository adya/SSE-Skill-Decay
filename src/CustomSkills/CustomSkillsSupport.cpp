#include "CustomSkillsSupport.h"
#include "CLIBUtil/string.hpp"
#include "API/Interfaces.h"
#include "DecayTracker.h"

namespace Decay::CustomSkillsSupport
{
	namespace
	{
		/// Skills of every menu, by group ID.
		std::map<std::string, MenuSkills, std::less<>> menus{};

		CustomSkills::CustomSkillsInterface* customSkillsInterface = nullptr;

		void RemoveSkills()
		{
			DecayTracker::GetInstance().DetachCustomSkills();
			menus.clear();
		}

		bool IsValid(const CustomSkills::SkillRegisteredMessage& skill)
		{
			const auto skillId = skill.skillID;

			if (!skillId || skillId[0] == '\0') {
				return false;
			}
			if (!skill.level || !skill.xp) {
				logger::info("Skipped custom skill '{}': Level and XP globals are required.", skillId);
				return false;
			}
			// Only skills with a short level global are leveled like vanilla ones.
			if (skill.level->type != RE::TESGlobal::Type::kShort) {
				logger::info("Skipped custom skill '{}': its level global must be of type short.", skillId);
				return false;
			}
			if (!skill.info || !skill.info->skill) {
				logger::error("Failed to register custom skill '{}': ActorValueInfo with valid skill info is required.", skillId);
				return false;
			}
			if (PlayerSkillData::IsDefaultSkill(skillId)) {
				logger::error("Cannot register custom skill '{}' because it conflicts with default skill names.", skillId);
				return false;
			}
			return true;
		}

		void StoreSkill(const CustomSkillKey& key, const CustomSkills::SkillRegisteredMessage& skill)
		{
			std::map<RE::FormID, int> raceBonuses{};
			DecayTracker::GetInstance().AddCustomSkill(key, skill.actorValue, skill.info, skill.level, skill.xp, skill.legendary, raceBonuses);

			logger::info("Registered custom skill '{}':", key);
			logger::info("\tImproveMult: {:.3f}; ImproveOffset: {:.3f}", skill.info->skill->improveMult, skill.info->skill->improveOffset);
			logger::info("\t{} legendary level bonuses;", skill.legendary ? "Supports" : "Doesn't support");
		}

		/// Key of the tracked skill that uses either of this skill's globals.
		std::optional<CustomSkillKey> FindSkillWithGlobals(const CustomSkills::SkillRegisteredMessage& skill)
		{
			const auto isUsed = [&](const RE::TESGlobal* global, const CustomSkillData& other) {
				return global == other.levelGlobal || global == other.xpGlobal;
			};

			for (const auto& [key, data] : DecayTracker::GetInstance().GetCustomSkills()) {
				if (isUsed(skill.level, *data) || isUsed(skill.xp, *data)) {
					return key;
				}
			}
			return std::nullopt;
		}

		void OnSkillRegistered(const CustomSkills::SkillRegisteredMessage& skill)
		{
			const CustomSkillKey key{ skill.groupID, skill.skillID };

			// Every skill of a menu is known for tinting, whether it decays or not.
			auto& menuSkill = menus[skill.groupID][skill.actorValue];
			menuSkill = { key };

			if (!IsValid(skill))
				return;

			// Every progress decays only once, as the skill that was registered first.
			if (const auto owner = FindSkillWithGlobals(skill)) {
				logger::info("Custom skill '{}' will not decay: its level or XP global is already used by skill '{}'.", key, *owner);
				return;
			}

			if (DecayTracker::GetInstance().GetCustomSkills().contains(key)) {
				logger::warn("Skipped a second skill '{}'. Every skill in a group needs its own \"id\".", key);
				return;
			}

			StoreSkill(key, skill);
			menuSkill.decays = true;
		}

		void OnMessage(SKSE::MessagingInterface::Message* a_message)
		{
			switch (a_message->type) {
			case CustomSkills::kCustomSkillsInterface:
				CustomSkills::QueryCustomSkillsInterface(a_message, customSkillsInterface);
				break;
			case CustomSkills::kSkillsCleared:
				logger::info("Custom Skills Framework is loading skills.");
				RemoveSkills();
				break;
			case CustomSkills::kSkillRegistered:
				if (CustomSkills::SkillRegisteredMessage skill; CustomSkills::QuerySkillRegistered(a_message, skill)) {
					OnSkillRegistered(skill);
				}
				break;
			case CustomSkills::kSkillsLoaded:
				logger::info("Received {} skills from Custom Skills Framework.", DecayTracker::GetInstance().GetCustomSkills().size());
				DecayTracker::GetInstance().FinishCustomSkillsReload();
				break;
			default:
				break;
			}
		}
	}

	const char* GetOpenGroupID()
	{
		return customSkillsInterface ? customSkillsInterface->GetCurrentGroupID() : nullptr;
	}

	const MenuSkills* GetOpenMenuSkills()
	{
		if (const auto groupId = GetOpenGroupID()) {
			if (const auto it = menus.find(std::string_view(groupId)); it != menus.end()) {
				return &it->second;
			}
		}
		return nullptr;
	}

	std::set<CustomSkillKey> GetMenuSkillKeys()
	{
		std::set<CustomSkillKey> keys;
		for (const auto& [groupId, menu] : menus) {
			for (const auto& [av, skill] : menu) {
				if (!skill.key.id.empty()) {
					keys.insert(skill.key);
				}
			}
		}
		return keys;
	}

	void Register()
	{
		if (SKSE::GetMessagingInterface()->RegisterListener("CustomSkills", OnMessage)) {
			logger::info("Listening to Custom Skills Framework.");
		}
	}
}

#include "DecayTracker.h"

// Windows COM headers (pulled in transitively via VR/DirectX) define `interface` as a macro for `struct`.
#undef interface

namespace Decay
{
	namespace
	{
		template <typename T>
		bool Write(SKSE::SerializationInterface* a_interface, const T& data)
		{
			return a_interface->WriteRecordData(&data, sizeof(T));
		}

		template <>
		bool Write(SKSE::SerializationInterface* a_interface, const std::string& data)
		{
			const std::size_t size = data.length();
			return a_interface->WriteRecordData(size) && a_interface->WriteRecordData(data.data(), static_cast<std::uint32_t>(size));
		}

		template <typename T>
		bool Read(SKSE::SerializationInterface* a_interface, T& result)
		{
			return a_interface->ReadRecordData(&result, sizeof(T));
		}

		template <>
		bool Read(SKSE::SerializationInterface* a_interface, std::string& result)
		{
			std::size_t size = 0;
			if (!a_interface->ReadRecordData(size)) {
				return false;
			}
			if (size > 0) {
				result.resize(size);
				if (!a_interface->ReadRecordData(result.data(), static_cast<std::uint32_t>(size))) {
					return false;
				}
			} else {
				result = "";
			}
			return true;
		}
	}

	constexpr std::uint32_t serializationKey = 'SKDC';
	constexpr std::uint32_t skillUsageRecordType = 'SKUS';
	constexpr std::uint32_t customSkillUsageRecordType = 'CSKU';
	constexpr std::uint32_t skillUsageVersion = 1;
	constexpr std::uint32_t customSkillUsageVersion = 2;

	bool Write(SKSE::SerializationInterface* a_interface, const SkillUsage& skill)
	{
		return Write(a_interface, skill.daysPassedWhenLastUsed) &&
		       Write(a_interface, skill.lastKnownLevel) &&
		       Write(a_interface, skill.lastKnownXP) &&
		       Write(a_interface, skill.lastKnownLegendaryLevel) &&
		       Write(a_interface, skill.lastKnownHighestLevel) &&
		       Write(a_interface, skill.isDecaying) &&
		       Write(a_interface, skill.daysPassedWhenLastUpdated);
	}

	bool Read(SKSE::SerializationInterface* a_interface, SkillUsage& skill)
	{
		return Read(a_interface, skill.daysPassedWhenLastUsed) &&
		       Read(a_interface, skill.lastKnownLevel) &&
		       Read(a_interface, skill.lastKnownXP) &&
		       Read(a_interface, skill.lastKnownLegendaryLevel) &&
		       Read(a_interface, skill.lastKnownHighestLevel) &&
		       Read(a_interface, skill.isDecaying) &&
		       Read(a_interface, skill.daysPassedWhenLastUpdated);
	}

	void DecayTracker::Register()
	{
		const auto serializationInterface = SKSE::GetSerializationInterface();
		serializationInterface->SetUniqueID(serializationKey);
		serializationInterface->SetSaveCallback(Save);
		serializationInterface->SetLoadCallback(Load);
		serializationInterface->SetRevertCallback(Revert);

		if (const auto ui = RE::UI::GetSingleton()) {
			ui->AddEventSink(&GetInstance());
		}
	}

	void DecayTracker::Load(SKSE::SerializationInterface* interface)
	{
		logger::info("{:*^30}", " LOADING ");

		std::uint32_t type, version, length;

		auto& tracker = GetInstance();
		tracker.lastDaysPassed = 0.0f;

		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			tracker[skill].Init(tracker.defaultSkills[skill], tracker[skill].GetConfig());
		}
		for (const auto& [key, skillData] : tracker.customSkills) {
			tracker.customSkillUsages[key].Init(skillData, tracker.customSkillConfigs[key]);
		}

		Skill skill = Skill::kOneHanded;
		while (interface->GetNextRecordInfo(type, version, length)) {
			if (type == skillUsageRecordType) {
				if (skill >= Skill::kTotal) {
					logger::warn("More default skill records than expected, skipping.");
					continue;
				}
				switch (version) {
				case 1:
					if (Read(interface, tracker[skill])) {
						logger::info("Loaded usage for {}", SkillName(skill));
					} else {
						tracker[skill].SetUsed(RE::Calendar::GetSingleton());
						logger::error("Failed to load usage for '{}'. SkillUsage will be reset.", SkillName(skill));
					}
					break;
				default:
					logger::error("Unsupported SkillUsage version: {} for '{}'. SkillUsage will be reset.", version, SkillName(skill));
					break;
				}
				Inc(skill);
			} else if (type == customSkillUsageRecordType) {
				switch (version) {
				case 1:
				case 2:
					{
						std::string data;
						if (!Read(interface, data)) {
							logger::error("Failed to load usage for custom skill. Record will be skipped.");
							break;
						}
						const auto saved = CustomSkillKey::FromName(data);
						// Records made before groups existed have only the ID.
						const auto key = saved.group.empty()                  ? tracker.FindFirstSkillKey(saved.id) :
						                 tracker.customSkills.contains(saved) ? std::optional(saved) :
						                                                        std::nullopt;
						if (!key) {
							logger::info("Discarding saved usage for unregistered custom skill '{}'.", saved);
							break;
						}
						// A copy keeps the skill and config, and leaves the entry intact if the record is broken.
						auto usage = tracker.customSkillUsages[*key];
						if (Read(interface, usage)) {
							tracker.customSkillUsages[*key] = usage;
							logger::info("Loaded usage for '{}'", key->GetName());
						} else {
							logger::error("Failed to load usage for '{}'. SkillUsage will be reset.", key->GetName());
						}
						break;
					}
				default:
					logger::error("Unsupported custom SkillUsage version: {}. Record will be skipped.", version);
					break;
				}
			}
		}
	}

	void DecayTracker::Save(SKSE::SerializationInterface* interface)
	{
		logger::info("{:*^30}", " SAVING ");

		auto& tracker = GetInstance();

		// Before saving, we want to make sure that skill usage is at the most recent state.
		// This avoid situations when player gains XP or levels up a skill and immediately saves. This would
		tracker.UpdateSkillUsage(RE::Calendar::GetSingleton());

		for (Skill skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			if (interface->OpenRecord(skillUsageRecordType, skillUsageVersion)) {
				if (Write(interface, tracker[skill])) {
					logger::info("Saved usage for '{}'", SkillName(skill));
				} else {
					logger::error("Failed to save usage for '{}'", SkillName(skill));
				}
			}
		}

		for (const auto& [key, usage] : tracker.customSkillUsages) {
			if (interface->OpenRecord(customSkillUsageRecordType, customSkillUsageVersion)) {
				if (Write(interface, key.GetName()) && Write(interface, usage)) {
					logger::info("Saved usage for '{}'", key.GetName());
				} else {
					logger::error("Failed to save usage for '{}'", key.GetName());
				}
			}
		}
	}

	void DecayTracker::Revert(SKSE::SerializationInterface*)
	{
		logger::info("{:*^30}", " REVERTING ");
		auto& tracker = GetInstance();
		tracker.lastDaysPassed = 0.0f;
		for (Skill skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			tracker[skill].Revert();
			logger::info("Reverted usage for '{}'", SkillName(skill));
		}
		for (auto& [key, usage] : tracker.customSkillUsages) {
			usage.Revert();
			logger::info("Reverted usage for '{}'", key.GetName());
		}
	}
}

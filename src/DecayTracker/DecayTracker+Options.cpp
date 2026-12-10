#include "DecayTracker.h"
#include "CLIBUtil/distribution.hpp"
#include "CLIBUtil/simpleINI.hpp"
#include "CLIBUtil/string.hpp"
#include "CustomSkillsSupport.h"
#include "UserSettings.h"

namespace Decay
{
	/// Adds all INIs to `ini` in the order of their priority, so that keys of later files replace those of earlier ones.
	void MergeConfigs(CSimpleIniA& ini)
	{
		auto files = clib_util::distribution::get_configs_paths(R"(Data\SKSE\Plugins\SkillDecay)");
		std::erase_if(files, [](const auto& path) { return path.filename() == UserSettings::FILE_NAME; });

		if (files.empty()) {
			logger::info(R"(No configs found in Data\SKSE\Plugins\SkillDecay\ folder. Default options will be used.)");
		}

		std::filesystem::path legacyConfigPath = R"(Data\SKSE\Plugins\SkillDecay.ini)";
		if (std::filesystem::exists(legacyConfigPath)) {
			files.insert(files.begin(), legacyConfigPath);  // Legacy config is a fallback for the others.
		}

		// Changes made in the in-game menu take priority, so they are loaded last.
		if (const auto menuPath = UserSettings::GetPath(); std::filesystem::exists(menuPath)) {
			files.push_back(menuPath);
		}

		logger::info("{} matching inis found", files.size());

		for (const auto& path : files) {
			logger::info("\tINI : {}", path.string());
			if (ini.LoadFile(path.c_str()) < 0) {
				logger::error("Failed to read {}", path.string());
			}
		}
	}

	/// Replaces tints of the config with those that the section defines.
	void ReadTints(const CSimpleIniA& ini, const char* section, DecayConfig& config)
	{
		const auto read = [&](const char* key, RE::GColor& color) {
			if (const std::string value = ini.GetValue(section, key, ""); !value.empty()) {
				color = clib_util::string::to_color(value).value_or(color);
			}
		};

		read("cDecayTint", config.decayTint);
		read("cTint", config.normalTint);
	}

	/// Replaces options of the config with those that the section defines.
	void ReadSettings(const CSimpleIniA& ini, const char* section, DecayConfig& config)
	{
		const auto readFloat = [&](const char* key, float& value) { value = static_cast<float>(ini.GetDoubleValue(section, key, value)); };
		const auto readInt = [&](const char* key, int& value) { value = static_cast<int>(ini.GetLongValue(section, key, value)); };

		readFloat("fDecayGracePeriod", config.gracePeriod);
		readFloat("fDecayInterval", config.interval);
		readInt("iDecayLevelOffset", config.levelOffset);
		readInt("iBaselineLevelOffset", config.baselineLevelOffset);
		readFloat("fDecayXPDamping", config.damping);
		readFloat("fDecayXPDifficultyMult", config.difficultyMult);
		readInt("iDecayLevelCap", config.levelCap);
		readFloat("fLegendarySkillXPDamping", config.legendarySkillDamping);
		readFloat("fMinDaysPerLevel", config.minDaysPerLevel);
		readFloat("fMaxDaysPerLevel", config.maxDaysPerLevel);
		readInt("iDifficulty", config.difficultyOverride);
		config.scaleWithTimescale = ini.GetBoolValue(section, "bScaleWithTimescale", config.scaleWithTimescale);
		ReadTints(ini, section, config);
	}

	void ValidateConfig(DecayConfig& config, const DecayConfig& defaults)
	{
		if (config.interval <= 0) {
			config.interval = defaults.interval;
		}

		if (config.damping <= 0) {
			config.damping = defaults.damping;
		}

		if (config.legendarySkillDamping < 1) {
			config.legendarySkillDamping = defaults.legendarySkillDamping;
		}

		if (config.minDaysPerLevel < 0) {
			config.minDaysPerLevel = defaults.minDaysPerLevel;
		}

		if (config.maxDaysPerLevel < 0) {
			config.maxDaysPerLevel = defaults.maxDaysPerLevel;
		} else if (config.maxDaysPerLevel < config.minDaysPerLevel) {
			config.maxDaysPerLevel = config.minDaysPerLevel + config.maxDaysPerLevel;
		}

		config.difficultyOverride = std::min(config.difficultyOverride, 5);
		config.baselineLevelOffset = std::max(config.baselineLevelOffset, -1);
	}

	void LogSkillConfig(std::string skillName, const DecayConfig& config)
	{
		static constexpr std::string_view difficultyNames[] = { "Novice", "Apprentice", "Adept", "Expert", "Master", "Legendary" };

		logger::info("{:>16} | {:^12} | {:^14} | {:^15} | {:^12} | {:^10} | {:^15} | {:^7} | {:^17} | {:^9} | {:^14} | {:^14} | {:^10}",
			skillName,
			std::signbit(config.gracePeriod) ? "Auto" : std::format("{:.1f}h", config.gracePeriod),
			std::format("{:.1f}h", config.interval),
			config.baselineLevelOffset < 0 ? "Auto" : std::format("{}", config.baselineLevelOffset),
			config.levelOffset,
			config.difficultyOverride < 0 ? "Auto" : difficultyNames[config.difficultyOverride],
			std::signbit(config.difficultyMult) ? "Auto" : std::format("{:.2f}", config.difficultyMult),
			std::format("/{:.2f}", config.damping),
			std::format("+{:.0f}%", (config.legendarySkillDamping - 1) * 100.0f),
			config.levelCap == INT_MAX ? "Auto" : (config.levelCap == 0 ? "Current" : std::format("{}", config.levelCap)),
			std::format("{:.1f}d", config.minDaysPerLevel),
			std::format("{:.1f}d", config.maxDaysPerLevel),
			config.scaleWithTimescale ? "Relative" : "Fixed");
	}

	void DecayTracker::LoadSettings()
	{
		logger::info("{:*^30}", " OPTIONS ");

		UserSettings::Load();

		CSimpleIniA ini{ true };  // UTF-8
		MergeConfigs(ini);

		trackingRate = static_cast<float>(ini.GetDoubleValue("", "fTrackingRate", DEFAULT_TRACKING_RATE));
		if (trackingRate <= 0) {
			trackingRate = DEFAULT_TRACKING_RATE;
		}
		logSkillUsage = ini.GetBoolValue("", "bLogSkillUsage", false);
		logStatsMenuTree = ini.GetBoolValue("", "bLogStatsMenuTree", false);
		std::string tintPathList = ini.GetValue("", "sTintPaths", "");
		if (tintPathList.empty()) {
			tintPathList = DEFAULT_TINT_PATHS;
		}

		forcedKeys.clear();
		CSimpleIniA::TNamesDepend allKeys;
		ini.GetAllKeys("All", allKeys);
		for (const auto& key : allKeys) {
			forcedKeys.emplace(key.pItem);
		}

		tintPaths = TintPath::ParseList(tintPathList);

		defaultOptions = DecayConfig();
		ReadSettings(ini, "", defaultOptions);

		DecayConfig defaultConfigs[Skill::kTotal] = {
			/* One-Handed */ DecayConfig(),
			/* Two-Handed */ DecayConfig(),
			/* Archery */ DecayConfig(),
			/* Block */ DecayConfig(),
			/* Smithing */ DecayConfig(2),
			/* Heavy Armor */ DecayConfig(),
			/* Light Armor */ DecayConfig(),
			/* Pickpocket */ DecayConfig(2),
			/* Lockpicking */ DecayConfig(2),
			/* Sneaking */ DecayConfig(1.5f),
			/* Alchemy */ DecayConfig(),
			/* Speech */ DecayConfig(),
			/* Alteration */ DecayConfig(),
			/* Conjuration */ DecayConfig(),
			/* Destruction */ DecayConfig(),
			/* Illusion */ DecayConfig(),
			/* Restoration */ DecayConfig(),
			/* Enchanting */ DecayConfig(1.25f)
		};

		logger::info("{}", logSkillUsage ? "Logging Skill Usage enabled" : "Logging Skill Usage disabled");
		auto formattedRate = trackingRate < 1.0f ? std::format("{:.2f} in-game minutes", trackingRate * 60.0f) : std::format("{:.2f} in-game hours", trackingRate);
		logger::info("Tracking Rate: once every {}", formattedRate);
		logger::info("Tint Paths: {}", tintPathList);

		logger::info("{:>16} | {:^12} | {:^14} | {:^15} | {:^12} | {:^10} | {:^15} | {:^7} | {:^17} | {:^9} | {:^14} | {:^14} | {:^10}",
			"Skill", "Grace Period", "Decay Duration", "Baseline Offset", "Extra Offset", "Difficulty", "Difficulty Mult", "Damping", "Legendary Damping", "Decay Cap", "Min Decay Days", "Max Decay Days", "Timescale");
		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			auto config = defaultConfigs[skill];
			ReadSettings(ini, "", config);
			ReadSettings(ini, PlayerSkillData::DEFAULT_SKILL_NAMES[skill], config);
			ReadSettings(ini, "All", config);

			ValidateConfig(config, defaultConfigs[skill]);

			skillConfigs[skill] = config;
			LogSkillConfig(SkillName(skill), config);
		}

		std::set<CustomSkillKey> customKeys{};
		for (const auto& [key, skillData] : customSkills) {
			customKeys.insert(key);
		}
		// Skills that don't decay still need their tint.
		for (const auto& key : CustomSkillsSupport::GetMenuSkillKeys()) {
			customKeys.insert(key);
		}

		if (!customKeys.empty()) {
			logger::info("{:->16} | {:-^12} | {:-^14} | {:-^15} | {:-^12} | {:-^10} | {:-^15} | {:-^7} | {:-^17} | {:-^9} | {:-^14} | {:-^14} | {:-^10}",
				"", "", "", "", "", "", "", "", "", "", "", "", "");
		}

		DecayConfig empty{};
		for (const auto& key : customKeys) {
			DecayConfig config{};
			ReadSettings(ini, "", config);
			if (FindFirstSkillKey(key.id) == key) {
				ReadSettings(ini, key.id.c_str(), config);
			} else if (!PlayerSkillData::IsDefaultSkill(key.id)) {
				// Tints of "[skillId]" apply to the skill in every group.
				ReadTints(ini, key.id.c_str(), config);
			}
			// "[groupId:skillId]" is more specific, so it takes priority over "[skillId]".
			if (!key.group.empty()) {
				ReadSettings(ini, key.GetName().c_str(), config);
			}
			ReadSettings(ini, "All", config);

			ValidateConfig(config, empty);

			customSkillConfigs[key] = config;
			if (customSkills.contains(key)) {
				LogSkillConfig(key.GetName(), config);
			}
		}

		// A loaded save may have a character of a different race.
		ApplyPlayerRace();

		initialized = true;
	}
}

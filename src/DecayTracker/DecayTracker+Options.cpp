#include "DecayTracker.h"
#include "CLIBUtil/distribution.hpp"
#include "CLIBUtil/simpleINI.hpp"
#include "CLIBUtil/string.hpp"
#include "CustomSkillsSupport.h"
#include "UserSettings.h"

namespace Decay
{
	struct PartialDecayConfig
	{
		std::optional<float>      gracePeriod;
		std::optional<float>      interval;
		std::optional<int>        baselineLevelOffset;
		std::optional<int>        levelOffset;
		std::optional<float>      difficultyMult;
		std::optional<int>        difficultyOverride;
		std::optional<float>      damping;
		std::optional<float>      legendarySkillDamping;
		std::optional<int>        levelCap;
		std::optional<float>      minDaysPerLevel;
		std::optional<float>      maxDaysPerLevel;
		std::optional<RE::GColor> decayTint;
		std::optional<RE::GColor> normalTint;
		std::optional<bool>       scaleWithTimescale;

		void ApplyTo(DecayConfig& config) const
		{
			if (gracePeriod.has_value()) {
				config.gracePeriod = gracePeriod.value();
			}
			if (interval.has_value()) {
				config.interval = interval.value();
			}
			if (baselineLevelOffset.has_value()) {
				config.baselineLevelOffset = baselineLevelOffset.value();
			}
			if (levelOffset.has_value()) {
				config.levelOffset = levelOffset.value();
			}
			if (difficultyMult.has_value()) {
				config.difficultyMult = difficultyMult.value();
			}
			if (difficultyOverride.has_value()) {
				config.difficultyOverride = difficultyOverride.value();
			}
			if (damping.has_value()) {
				config.damping = damping.value();
			}
			if (legendarySkillDamping.has_value()) {
				config.legendarySkillDamping = legendarySkillDamping.value();
			}
			if (levelCap.has_value()) {
				config.levelCap = levelCap.value();
			}
			if (minDaysPerLevel.has_value()) {
				config.minDaysPerLevel = minDaysPerLevel.value();
			}
			if (maxDaysPerLevel.has_value()) {
				config.maxDaysPerLevel = maxDaysPerLevel.value();
			}
			if (decayTint.has_value()) {
				config.decayTint = decayTint.value();
			}
			if (normalTint.has_value()) {
				config.normalTint = normalTint.value();
			}
			if (scaleWithTimescale.has_value()) {
				config.scaleWithTimescale = scaleWithTimescale.value();
			}
		}
	};

	void ReadTints(const CSimpleIniA& ini, const char* section, PartialDecayConfig& config)
	{
		std::string color = ini.GetValue(section, "cDecayTint", "");

		if (!color.empty()) {
			config.decayTint = clib_util::string::to_color(color);
		}

		color = ini.GetValue(section, "cTint", "");

		if (!color.empty()) {
			config.normalTint = clib_util::string::to_color(color);
		}
	}

	void ReadSettings(const CSimpleIniA& ini, const char* section, PartialDecayConfig& config)
	{
		if (!ini.SectionExists(section)) {
			return;
		}

		if (ini.KeyExists(section, "fDecayGracePeriod"))
			config.gracePeriod = ini.GetDoubleValue(section, "fDecayGracePeriod");
		if (ini.KeyExists(section, "fDecayInterval"))
			config.interval = ini.GetDoubleValue(section, "fDecayInterval");
		if (ini.KeyExists(section, "iDecayLevelOffset"))
			config.levelOffset = ini.GetLongValue(section, "iDecayLevelOffset");
		if (ini.KeyExists(section, "iBaselineLevelOffset"))
			config.baselineLevelOffset = ini.GetLongValue(section, "iBaselineLevelOffset");
		if (ini.KeyExists(section, "fDecayXPDamping"))
			config.damping = ini.GetDoubleValue(section, "fDecayXPDamping");
		if (ini.KeyExists(section, "fDecayXPDifficultyMult"))
			config.difficultyMult = ini.GetDoubleValue(section, "fDecayXPDifficultyMult");
		if (ini.KeyExists(section, "iDecayLevelCap"))
			config.levelCap = ini.GetLongValue(section, "iDecayLevelCap");
		if (ini.KeyExists(section, "fLegendarySkillXPDamping"))
			config.legendarySkillDamping = ini.GetDoubleValue(section, "fLegendarySkillXPDamping");
		if (ini.KeyExists(section, "fMinDaysPerLevel"))
			config.minDaysPerLevel = ini.GetDoubleValue(section, "fMinDaysPerLevel");
		if (ini.KeyExists(section, "fMaxDaysPerLevel"))
			config.maxDaysPerLevel = ini.GetDoubleValue(section, "fMaxDaysPerLevel");
		if (ini.KeyExists(section, "iDifficulty"))
			config.difficultyOverride = ini.GetLongValue(section, "iDifficulty");
		if (ini.KeyExists(section, "bScaleWithTimescale"))
			config.scaleWithTimescale = ini.GetBoolValue(section, "bScaleWithTimescale");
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
		// Every negative value means automatic, which is stored as -1.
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

		// Options that are not present in any INI must return to their defaults on reload.
		trackingRate = DEFAULT_TRACKING_RATE;
		logSkillUsage = false;
		logStatsMenuTree = false;
		forcedKeys.clear();
		std::string tintPathList = DEFAULT_TINT_PATHS;
		UserSettings::Load();

		auto files = clib_util::distribution::get_configs_paths(R"(Data\SKSE\Plugins\SkillDecay)");
		std::erase_if(files, [](const auto& path) { return path.filename() == UserSettings::FILE_NAME; });

		std::map<std::string, PartialDecayConfig> configs{};
		PartialDecayConfig                        defaultConfig{};    // no sections
		PartialDecayConfig                        overwriteConfig{};  // [All]

		for (auto skill = Skill::kOneHanded; skill < Skill::kTotal; Inc(skill)) {
			configs[PlayerSkillData::DEFAULT_SKILL_NAMES[skill]] = PartialDecayConfig();
		}

		std::map<CustomSkillKey, PartialDecayConfig> customConfigs{};
		for (const auto& [key, skillData] : customSkills) {
			customConfigs[key] = PartialDecayConfig();
		}
		// Skills that don't decay still need their tint.
		for (const auto& key : CustomSkillsSupport::GetMenuSkillKeys()) {
			customConfigs.try_emplace(key);
		}

		if (files.empty()) {
			logger::info(R"(No configs found in Data\SKSE\Plugins\SkillDecay\ folder. Default options will be used.)");
		}

		std::filesystem::path legacyConfigPath = R"(Data\SKSE\Plugins\SkillDecay.ini)";
		if (std::filesystem::exists(legacyConfigPath)) {
			files.push_back(legacyConfigPath);  // Support legacy config.
		}

		// Changes made in the in-game menu take priority, so they are loaded last.
		if (const auto menuPath = UserSettings::GetPath(); std::filesystem::exists(menuPath)) {
			files.push_back(menuPath);
		}

		logger::info("{} matching inis found", files.size());

		for (const auto& path : files) {
			logger::info("\tINI : {}", path.string());

			CSimpleIniA ini{};
			ini.SetUnicode();
			ini.SetMultiKey(false);

			if (ini.LoadFile(path.c_str()) >= 0) {
				float defaultTrackingRate = trackingRate;
				trackingRate = ini.GetDoubleValue("", "fTrackingRate", trackingRate);
				logSkillUsage = ini.GetBoolValue("", "bLogSkillUsage", logSkillUsage);
				logStatsMenuTree = ini.GetBoolValue("", "bLogStatsMenuTree", logStatsMenuTree);
				if (const std::string paths = ini.GetValue("", "sTintPaths", ""); !paths.empty()) {
					tintPathList = paths;
				}
				if (trackingRate <= 0) {
					trackingRate = defaultTrackingRate;
				}

				// Load default and overwrite global configs that will affect all skills.
				ReadSettings(ini, "", defaultConfig);
				ReadSettings(ini, "All", overwriteConfig);

				CSimpleIniA::TNamesDepend keys;
				ini.GetAllKeys("All", keys);
				for (const auto& key : keys) {
					forcedKeys.emplace(key.pItem);
				}

				for (auto& [section, config] : configs) {
					ReadSettings(ini, section.c_str(), config);
				}

				// Both forms are read file by file, so that later files take priority whichever form they use.
				for (auto& [key, config] : customConfigs) {
					if (FindFirstSkillKey(key.id) == key) {
						ReadSettings(ini, key.id.c_str(), config);
					} else if (!PlayerSkillData::IsDefaultSkill(key.id)) {
						// Tints of "[skillId]" apply to the skill in every group.
						ReadTints(ini, key.id.c_str(), config);
					}
					if (!key.group.empty()) {
						ReadSettings(ini, key.GetName().c_str(), config);
					}
				}
			}
		}

		tintPaths = TintPath::ParseList(tintPathList);

		defaultOptions = DecayConfig();
		defaultConfig.ApplyTo(defaultOptions);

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
			defaultConfig.ApplyTo(config);
			configs[PlayerSkillData::DEFAULT_SKILL_NAMES[skill]].ApplyTo(config);
			configs.erase(PlayerSkillData::DEFAULT_SKILL_NAMES[skill]);
			overwriteConfig.ApplyTo(config);

			ValidateConfig(config, defaultConfigs[skill]);

			skillConfigs[skill] = config;
			LogSkillConfig(SkillName(skill), config);
		}

		if (!customConfigs.empty()) {
			logger::info("{:->16} | {:-^12} | {:-^14} | {:-^15} | {:-^12} | {:-^10} | {:-^15} | {:-^7} | {:-^17} | {:-^9} | {:-^14} | {:-^14} | {:-^10}",
				"", "", "", "", "", "", "", "", "", "", "", "", "");
		}

		DecayConfig empty{};
		for (const auto& [key, customConfig] : customConfigs) {
			DecayConfig config{};
			defaultConfig.ApplyTo(config);
			customConfig.ApplyTo(config);
			overwriteConfig.ApplyTo(config);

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

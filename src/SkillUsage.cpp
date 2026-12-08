#include "SkillUsage.h"
#include "Options.h"
#include "RE/A/ActorValueList.h"
#include "RE/P/PlayerCharacter.h"
#include <algorithm>
#include <cassert>

namespace Decay
{
	void SkillUsage::Init(BaseSkillData* skill, const DecayConfig& config)
	{
		assert(skill);
		this->skill = skill;
		this->decay = config;
	}

	void SkillUsage::Init(BaseSkillData* skill, DecayConfig& config)
	{
		Init(skill, std::move(config));
	}

	void SkillUsage::Revert()
	{
		daysPassedWhenLastUsed = 0;
		lastKnownLevel = -1;
		lastKnownXP = -1;
		lastKnownHighestLevel = -1;
		lastKnownLegendaryLevel = 0;
		isDecaying = false;
		daysPassedWhenLastUpdated = 0;
	}

	bool SkillUsage::IsInitialized() const
	{
		return lastKnownLevel >= 0 && lastKnownXP >= 0;
	}

	SkillUsage::State SkillUsage::Update(const RE::Calendar* calendar)
	{
		assert(skill);
		auto state = State::kIdle;

		if (!IsInitialized() || WasUsed()) {
			SetUsed(calendar);
			state = State::kUsed;
		} else {
			// Something else may have lowered the skill (console, API, another mod). Practice continues from there.
			if (skill->GetLevel() < lastKnownLevel || skill->GetXP() < lastKnownXP) {
				RememberProgress();
			}
			if (IsStale(calendar)) {
				MarkDecaying(calendar);
			}
			if (IsDecaying()) {
				Decay(calendar);
				state = State::kDecayed;
			}
		}

		// Time moves on even while the skill doesn't decay, so that it can't be applied to the skill later.
		daysPassedWhenLastUpdated = calendar->GetDaysPassed();
		return state;
	}

	bool SkillUsage::WasUsed() const
	{
		assert(skill);

		const auto level = skill->GetLevel();
		return skill->GetLegendaryLevel() > lastKnownLegendaryLevel ||
		       level > lastKnownLevel ||
		       // XP of different levels can't be compared. 0.5f to make sure that we only count proper XP gains (at least +1)
		       (level == lastKnownLevel && skill->GetXP() - lastKnownXP > 0.5f);
	}

	void SkillUsage::RememberProgress()
	{
		assert(skill);
		lastKnownLevel = skill->GetLevel();
		lastKnownXP = skill->GetXP();
	}

	void SkillUsage::SetUsed(const RE::Calendar* calendar)
	{
		assert(skill);
		RememberProgress();
		int legLevel = skill->GetLegendaryLevel();
		if (legLevel > lastKnownLegendaryLevel) {
			// The skill was reset, or it's already legendary when first tracked.
			lastKnownHighestLevel = std::max(GetStartingLevel(), lastKnownLevel);
		} else {
			lastKnownHighestLevel = std::max(lastKnownHighestLevel, lastKnownLevel);
		}
		lastKnownLegendaryLevel = legLevel;

		daysPassedWhenLastUsed = calendar->GetDaysPassed();
		isDecaying = false;
	}

	void SkillUsage::ResetDecay()
	{
		daysPassedWhenLastUsed = RE::Calendar::GetSingleton()->GetDaysPassed();
		isDecaying = false;
	}

	bool SkillUsage::IsStale(const RE::Calendar* calendar) const
	{
		// If already decaying, no need to check further
		if (isDecaying)
			return false;

		auto hoursPassed = (calendar->GetDaysPassed() - daysPassedWhenLastUsed) * 24.0f;
		return hoursPassed >= GetGracePeriod();
	}

	void SkillUsage::MarkDecaying(const RE::Calendar* calendar)
	{
		isDecaying = true;
		// Decay counts from the end of the grace period, which a long jump in time can leave far behind.
		// But never from before the previous update, so that a shortened grace period doesn't decay anything retroactively.
		const float graceEnd = daysPassedWhenLastUsed + GetGracePeriod() / 24.0f;
		daysPassedWhenLastUpdated = std::min(std::max(graceEnd, daysPassedWhenLastUpdated), calendar->GetDaysPassed());
	}

	bool SkillUsage::IsDecaying() const
	{
		if (!isDecaying) {
			return false;
		}

		assert(skill);

		auto cap = GetDecayCapLevel();
		auto level = skill->GetLevel();

		// If we're above the cap level, we should be decaying. If we're at the cap level, we can still decay if there's some XP to decay.
		return level == cap ? skill->GetXP() > 0 : level > cap;
	}

	void SkillUsage::Decay(const RE::Calendar* calendar)
	{
		assert(isDecaying);
		assert(skill);

		const float hoursPassed = (calendar->GetDaysPassed() - daysPassedWhenLastUpdated) * 24.0f;

		const float intervalDays = decay.interval / 24.0f;
		float       elapsedDays = hoursPassed / GetDecayInterval() * intervalDays;

		// XP lost per interval. It's the same at every level, and smaller for skills that the race is good at.
		const float mult = GetDifficultyMult() / (decay.damping * GetLegendaryMult());
		const float baseXP = skill->CalculateLevelThresholdXP(GetDecayTargetLevel()) * mult;

		// A long jump in time is applied in steps of at most a day, so that the rate follows the level as it drops.
		while (elapsedDays > 0 && baseXP > 0 && IsDecaying()) {  // A zero multiplier disables decay.
			const float levelXP = skill->CalculateLevelThresholdXP(skill->GetLevel());
			if (levelXP <= 0) {
				break;
			}

			// Days that it takes to lose the current level, kept within limits,
			// so that low levels don't vanish at once and high levels don't take ages.
			float days = std::max(levelXP / baseXP * intervalDays, decay.minDaysPerLevel);
			if (decay.maxDaysPerLevel > 0) {
				days = std::min(days, decay.maxDaysPerLevel);
			}

			const float step = std::min(elapsedDays, 1.0f);
			float       decayXP = levelXP / days * step;
			DecaySkill(decayXP, true);  // standard decay always affects levels, the levelCap in config will control the actual limit.
			elapsedDays -= step;
		}

		RememberProgress();
	}

	void SkillUsage::DecaySkill(float& decayXPAmount, bool decayLevels)
	{
		if (decayXPAmount <= 0.0f)
			return;

		if (!skill) {
			decayXPAmount = 0.0f;
			return;
		}

		float level = skill->GetLevel();
		float xp = skill->GetXP();

		if (xp >= decayXPAmount) {
			skill->SetXP(xp - decayXPAmount);
			decayXPAmount = 0.0f;
		} else if (!decayLevels || level <= GetDecayCapLevel()) {
			// We can't decay any further, so just reset XP.
			skill->SetXP(0.0f);
			decayXPAmount = 0.0f;
		} else {
			decayXPAmount -= xp;
			const float threshold = skill->CalculateLevelThresholdXP(level);  // XP of the whole level below.
			skill->ModLevel(-1);                                              // The level goes first, as XP of custom skills is relative to it.
			skill->SetXP(std::max(0.0f, threshold - 1));                      // -1 to be safe, so that we won't end up in invalid state where xp == levelThreshold.

			DecaySkill(decayXPAmount, decayLevels);
		}
	}

	inline int SkillUsage::GetStartingLevel() const
	{
		assert(skill);
		return skill->GetBaselineLevel() + skill->GetRaceBonus();
	}

	inline int SkillUsage::GetDecayTargetLevel() const
	{
		assert(skill);
		// Level 2 is the smallest we can go to avoid Decay XP equaling zero.
		return std::max(2, skill->GetBaselineLevel() + decay.baselineLevelOffset - skill->GetRaceBonus() - decay.levelOffset);
	}

	inline float SkillUsage::GetDifficultyMult() const
	{
		if (std::signbit(decay.difficultyMult)) {
			constexpr float difficultyMults[] = {
				1.0f,   // Novice
				1.25f,  // Apprentice
				1.5f,   // Adept
				1.75f,  // Expert
				2.0f,   // Master
				3.0f    // Legendary
			};
			return difficultyMults[GetDifficulty()];
		} else {
			return decay.difficultyMult;
		}
	}

	float SkillUsage::GetDecayInterval() const
	{
		return decay.interval * GetTimescaleRatio();
	}

	float SkillUsage::GetGracePeriod() const
	{
		if (std::signbit(decay.gracePeriod)) {
			assert(skill);
			float level = skill->GetLevel();
			float target = GetDecayTargetLevel();

			float ratio = target > level ? 1.0f : level / target;

			constexpr float difficultyMults[] = {
				3.0f,   // Novice
				2.0f,   // Apprentice
				1.75f,  // Adept
				1.5f,   // Expert
				1.25f,  // Master
				1.0f    // Legendary
			};

			auto diffMult = difficultyMults[GetDifficulty()];

			auto gracePeriodBase = ratio * diffMult * GetLegendaryMult() * GetTimescaleRatio();

			auto days = std::pow(std::max(1.0f, gracePeriodBase), 0.75f);

			return std::max(1.0f, days) * 24.0f;
		} else {
			return decay.gracePeriod * GetTimescaleRatio();
		}
	}

	float SkillUsage::GetLegendaryMult() const
	{
		assert(skill);
		return std::max(1.0f, 1 + (decay.legendarySkillDamping - 1) * skill->GetLegendaryLevel());
	}

	int SkillUsage::GetDifficulty() const
	{
		if (decay.difficultyOverride >= 0) {
			return decay.difficultyOverride;
		} else {
			return GetPlayerDifficulty();
		}
	}

	float SkillUsage::GetTimescaleRatio() const
	{
		if (decay.scaleWithTimescale) {
			constexpr float defaultTimescale = 20.0f;
			const float     currentTimescale = RE::Calendar::GetSingleton()->GetTimescale();
			return (currentTimescale > 0.0f) ? (currentTimescale / defaultTimescale) : 1.0f;
		} else {
			return 1.0f;
		}
	}

	inline int SkillUsage::GetDecayCapLevel() const
	{
		int effectiveLevelCap = decay.levelCap;

		if (decay.levelCap == INT_MAX) {
			constexpr int difficultyCaps[] = {
				-5,   // Novice
				-10,  // Apprentice
				-15,  // Adept
				-30,  // Expert
				-40,  // Master
				-500  // Legendary
			};
			effectiveLevelCap = difficultyCaps[GetDifficulty()];
		}

		if (effectiveLevelCap > 0) {
			assert(skill);
			float level = skill->GetLevel();
			return level >= effectiveLevelCap ? std::max(effectiveLevelCap, GetStartingLevel()) : GetStartingLevel();
		} else if (effectiveLevelCap <= 0) {
			return std::max(GetStartingLevel(), lastKnownHighestLevel + effectiveLevelCap);
		} else {
			return GetStartingLevel();
		}
	}
	void SkillUsage::UpdateBaselineLevel()
	{
		if (decay.baselineLevelOffset != -1 || !Player || !Player->GetRace()) {
			return;
		}

		int maxBonus = 0;
		for (const auto& boost : Player->GetRace()->data.skillBoosts) {
			maxBonus = std::max(maxBonus, static_cast<int>(boost.bonus));
		}
		decay.baselineLevelOffset = maxBonus;
	}
}

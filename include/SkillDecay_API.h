#pragma once

namespace SkillDecay
{
	constexpr auto PluginName = "SkillDecay";

	/// Available interface versions.
	enum class InterfaceVersion : uint8_t
	{
		kV2 = 2
	};

	class API
	{
	public:
		/// <summary>
		/// Checks whether the specified skill is currently decaying.
		/// </summary>
		/// <param name="avSkill">ActorValue of a skill to be checked. The ActorValue must point to a valid skill, otherwise false is returned.</param>
		/// <returns>Flag indicating whether the skill is currently decaying</returns>
		virtual bool IsDecaying(RE::ActorValue avSkill) noexcept = 0;

		/// <summary>
		/// Checks whether the specified skill is currently decaying.
		/// </summary>
		/// <param name="skill">Skill to be checked</param>
		/// <returns>Flag indicating whether the skill is currently decaying</returns>
		virtual bool IsDecaying(RE::PlayerCharacter::PlayerSkills::Data::Skill skill) noexcept = 0;

		/// <summary>
		/// Checks whether the specified custom skill is currently decaying.
		/// If skillId matches a default skill name, returns decay status of that skill and ignores groupId.
		/// </summary>
		/// <param name="groupId">Group of the custom skill, which is the name of its Custom Skills Framework config without extension. If nullptr or empty, the first skill with this ID is used.</param>
		/// <param name="skillId">Custom skill identifier or default skill name</param>
		/// <returns>Flag indicating whether the skill is currently decaying. False if the skill is not known.</returns>
		virtual bool IsDecaying(const char* groupId, const char* skillId) noexcept = 0;

		/// <summary>
		/// Applies decay to a specified skill, reducing its XP and optionally its levels.
		/// </summary>
		/// <param name="avSkill">The skill to decay, specified as an ActorValue. The ActorValue must point to a valid skill.</param>
		/// <param name="decayXP">The amount of XP to subtract from the skill.</param>
		/// <param name="decayLevels">If true and decayXP is larger than the skill's current XP, skill level will be reduced and remaining decayXP subtracted.</param>
		virtual void DecaySkill(RE::ActorValue avSkill, float decayXP, bool decayLevels) noexcept = 0;

		/// <summary>
		/// Applies decay to a specified skill, reducing its XP and optionally its levels.
		/// </summary>
		/// <param name="skill">The skill to decay.</param>
		/// <param name="decayXP">The amount of XP to subtract from the skill.</param>
		/// <param name="decayLevels">If true and decayXP is larger than the skill's current XP, skill level will be reduced and remaining decayXP subtracted.</param>
		virtual void DecaySkill(RE::PlayerCharacter::PlayerSkills::Data::Skill skill, float decayXP, bool decayLevels) noexcept = 0;

		/// <summary>
		/// Applies decay to a specified custom skill, reducing its XP and optionally its levels.
		/// If skillId matches a default skill name, decays that skill instead and ignores groupId.
		/// Does nothing if the skill is not known.
		/// </summary>
		/// <param name="groupId">Group of the custom skill, which is the name of its Custom Skills Framework config without extension. If nullptr or empty, the first skill with this ID is used.</param>
		/// <param name="skillId">Custom skill identifier or default skill name</param>
		/// <param name="decayXP">The amount of XP to subtract from the skill.</param>
		/// <param name="decayLevels">If true and decayXP is larger than the skill's current XP, skill level will be reduced and remaining decayXP subtracted.</param>
		virtual void DecaySkill(const char* groupId, const char* skillId, float decayXP, bool decayLevels) noexcept = 0;

		/// <summary>
		/// Resets decaying state of a specified skill, preventing it from decaying until it is applied again.
		///
		/// If the skill is not currently decaying, this function does nothing.
		/// </summary>
		/// <param name="avSkill">The skill to reset, specified as an ActorValue. The ActorValue must point to a valid skill.</param>
		virtual void ResetDecay(RE::ActorValue avSkill) noexcept = 0;

		/// <summary>
		/// Resets decaying state of a specified skill, preventing it from decaying until it is applied again.
		///
		/// If the skill is not currently decaying, this function does nothing.
		/// </summary>
		/// <param name="skill">The skill to reset.</param>
		virtual void ResetDecay(RE::PlayerCharacter::PlayerSkills::Data::Skill skill) noexcept = 0;

		/// <summary>
		/// Resets decaying state of a specified custom skill, preventing it from decaying until it is applied again.
		/// If skillId matches a default skill name, resets that skill instead and ignores groupId.
		///
		/// If the skill is not currently decaying or not known, this function does nothing.
		/// </summary>
		/// <param name="groupId">Group of the custom skill, which is the name of its Custom Skills Framework config without extension. If nullptr or empty, the first skill with this ID is used.</param>
		/// <param name="skillId">Custom skill identifier or default skill name</param>
		virtual void ResetDecay(const char* groupId, const char* skillId) noexcept = 0;
	};

	/// <summary>
	/// Asks SkillDecay for API. Must be called after all plugins are loaded.
	/// </summary>
	/// <returns>nullptr if SkillDecay is not installed or too old.</returns>
	inline API* RequestAPI()
	{
		const auto plugin = REX::W32::GetModuleHandleW(L"SkillDecay.dll");
		if (!plugin) {
			return nullptr;
		}
		const auto request = reinterpret_cast<void* (*)(InterfaceVersion)>(REX::W32::GetProcAddress(plugin, "RequestPluginAPI"));
		return request ? static_cast<API*>(request(InterfaceVersion::kV2)) : nullptr;
	}
}

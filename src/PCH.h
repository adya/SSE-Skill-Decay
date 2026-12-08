#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include <algorithm>
#include <spdlog/sinks/basic_file_sink.h>
#include <xbyak/xbyak.h>

#define DLLEXPORT __declspec(dllexport)

namespace logger = SKSE::log;
using namespace std::literals;

#include "Version.h"

using SkillData = RE::PlayerCharacter::PlayerSkills::Data::SkillData;
using Skill = RE::PlayerCharacter::PlayerSkills::Data::Skill;

#define Player RE::PlayerCharacter::GetSingleton()
#define AV(skill) static_cast<RE::ActorValue>(skill + 6)
#define SkillName(skill) RE::ActorValueList::GetActorValueName(AV(skill))
#define Inc(skill) \
	skill = static_cast<Skill>(static_cast<std::underlying_type_t<Skill>>(skill) + 1)

namespace Decay
{
	[[nodiscard]] inline RE::PlayerCharacter::PlayerSkills* GetPlayerSkills() noexcept
	{
		return REL::Module::IsVR() ? Player->GetVRPlayerRuntimeData()->skills : Player->GetPlayerRuntimeData().skills;
	}

	[[nodiscard]] inline std::int32_t GetPlayerDifficulty() noexcept
	{
		return REL::Module::IsVR() ? Player->GetVRPlayerRuntimeData()->difficulty : Player->GetPlayerRuntimeData().difficulty;
	}
}

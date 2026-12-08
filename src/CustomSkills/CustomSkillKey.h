#pragma once
#include <fmt/format.h>

namespace Decay
{
	struct CustomSkillKey
	{
		std::string group;
		std::string id;

		CustomSkillKey() = default;
		CustomSkillKey(std::string group, std::string id) :
			group(std::move(group)), id(std::move(id)) {}

		CustomSkillKey(const char* group, const char* id) :
			group(group ? group : ""), id(id ? id : "") {}

		/// Groups are ordered the way Custom Skills Framework reads them,
		/// so the first key with some ID is the skill that the framework finds by that ID.
		bool operator<(const CustomSkillKey& other) const
		{
			const auto less = [](std::string_view a, std::string_view b) {
				return std::ranges::lexicographical_compare(a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); });
			};
			if (less(group, other.group))
				return true;
			if (less(other.group, group))
				return false;
			return less(id, other.id);
		}

		bool operator==(const CustomSkillKey& other) const { return !(*this < other) && !(other < *this); }

		std::string GetName() const { return group.empty() ? id : group + ':' + id; }

		static CustomSkillKey FromName(std::string_view name)
		{
			const auto separator = name.find(':');
			if (separator == std::string_view::npos) {
				return { std::string(), std::string(name) };
			}
			return { std::string(name.substr(0, separator)), std::string(name.substr(separator + 1)) };
		}
	};
}

template <>
struct fmt::formatter<Decay::CustomSkillKey> : fmt::formatter<std::string>
{
	auto format(const Decay::CustomSkillKey& key, fmt::format_context& ctx) const
	{
		return fmt::formatter<std::string>::format(key.GetName(), ctx);
	}
};

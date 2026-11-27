#include "TintPath.h"
#include <regex>

namespace Decay
{
	namespace
	{
		/// Orders names so that numbers in them are compared by value: "instance99" goes before "instance100".
		bool NaturalLess(const std::string& lhs, const std::string& rhs)
		{
			const auto split = [](const std::string& name) {
				const auto digits = name.find_last_not_of("0123456789") + 1;
				return std::tuple(std::string_view(name).substr(0, digits), name.size() - digits, std::string_view(name).substr(digits));
			};
			return split(lhs) < split(rhs);
		}

		/// Gets the child display object at the position among all children of the parent, in the order of their names.
		bool GetChild(const RE::GFxValue& parent, std::size_t position, RE::GFxValue& child)
		{
			std::vector<std::string> names;
			parent.VisitMembers([&](const char* name, const RE::GFxValue& member) {
				if (member.IsDisplayObject()) {
					names.emplace_back(name);
				}
			});

			if (position >= names.size()) {
				return false;
			}

			std::ranges::sort(names, NaturalLess);
			return parent.GetMember(names[position].c_str(), &child);
		}
	}

	TintPath::TintPath(std::string_view pathTemplate)
	{
		// {n}, {n*M}, {n+B} or {n*M+B}. The numbers are limited in length, so that they always fit.
		static const std::regex placeholder{ R"(\{n(?:\*(\d{1,6}))?(?:\+(\d{1,6}))?\})" };

		std::string rest{ pathTemplate };
		std::smatch match;
		while (std::regex_search(rest, match, placeholder)) {
			Part part{ match.prefix().str(), true };
			if (match[1].matched) {
				part.multiplier = std::stoul(match[1].str());
			}
			if (match[2].matched) {
				part.offset = std::stoul(match[2].str());
			}
			parts.push_back(std::move(part));
			rest = match.suffix().str();
		}
		parts.push_back({ std::move(rest) });
	}

	std::vector<TintPath> TintPath::ParseList(std::string_view list)
	{
		static constexpr std::string_view whitespace = " \t\r\n";

		std::vector<TintPath> paths;
		while (!list.empty()) {
			const auto comma = list.find(',');
			auto       item = list.substr(0, comma);
			list.remove_prefix(comma == std::string_view::npos ? list.size() : comma + 1);

			const auto first = item.find_first_not_of(whitespace);
			if (first != std::string_view::npos) {
				item = item.substr(first, item.find_last_not_of(whitespace) - first + 1);
				paths.emplace_back(item);
			}
		}
		return paths;
	}

	void TintPath::Apply(RE::GFxMovieView* movie, std::size_t n, const RE::GColor& tint) const
	{
		const auto path = Resolve(n);

		auto position = path.find(".#");
		if (position == std::string::npos) {
			movie->SetColorTint(path.c_str(), tint);
			return;
		}

		RE::GFxValue element;
		if (!movie->GetVariable(&element, path.substr(0, position).c_str())) {
			return;
		}

		// Walk the rest of the path one segment at a time.
		while (position != std::string::npos) {
			const auto start = position + 1;
			position = path.find('.', start);
			const auto segment = path.substr(start, position == std::string::npos ? position : position - start);

			if (!element.IsDisplayObject()) {
				return;
			}

			RE::GFxValue next;
			if (segment.starts_with('#')) {
				std::size_t index = 0;
				const auto  end = segment.data() + segment.size();
				const auto [parsed, error] = std::from_chars(segment.data() + 1, end, index);
				if (error != std::errc() || parsed != end || !GetChild(element, index, next)) {
					return;
				}
			} else if (!element.GetMember(segment.c_str(), &next)) {
				return;
			}
			element = next;
		}

		if (element.IsDisplayObject()) {
			element.SetColorTint(tint);
		}
	}

	std::string TintPath::Resolve(std::size_t n) const
	{
		std::string path;
		for (const auto& part : parts) {
			path += part.text;
			if (part.hasNumber) {
				path += std::to_string(n * part.multiplier + part.offset);
			}
		}
		return path;
	}
}

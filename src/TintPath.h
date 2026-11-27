#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace Decay
{
	/// A template of a path to a Skills Menu element that is tinted for a skill.
	///
	/// "{n}" is replaced with the position of the skill in the Skills Menu, starting from 0.
	/// The position can be scaled and shifted for elements with sequential names: "{n*6}", "{n+94}", "{n*6+94}".
	///
	/// A "#N" segment stands for the Nth child of the preceding element, starting from 0, for elements whose names
	/// are generated: "ShortBar.#0". Children are ordered by name, with numbers compared by value.
	class TintPath
	{
	public:
		explicit TintPath(std::string_view pathTemplate);

		/// Splits a comma-separated list of templates.
		static std::vector<TintPath> ParseList(std::string_view list);

		/// Tints the element of the skill at the position. Does nothing if there is no such element.
		void Apply(RE::GFxMovieView* movie, std::size_t n, const RE::GColor& tint) const;

	private:
		/// Literal text followed by an optional number derived from the skill's position.
		struct Part
		{
			std::string text;
			bool        hasNumber = false;
			std::size_t multiplier = 1;
			std::size_t offset = 0;
		};

		std::vector<Part> parts;

		/// Substitutes the position into the template.
		std::string Resolve(std::size_t n) const;
	};
}

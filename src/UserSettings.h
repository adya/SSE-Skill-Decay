#pragma once

/// Settings changed through the in-game menu.
///
/// They are stored in a dedicated INI that is loaded after all other configs,
/// so hand-written INIs are never modified.
namespace Decay::UserSettings
{
	inline constexpr std::string_view FILE_NAME = "SkillDecay_Menu.ini";

	std::filesystem::path GetPath();

	/// Checks whether the menu INI defines the key. Empty section is the top of the file.
	bool Has(const std::string& section, const char* key);

	void Set(const std::string& section, const char* key, double value);
	void Set(const std::string& section, const char* key, long value);
	void Set(const std::string& section, const char* key, bool value);
	void Set(const std::string& section, const char* key, const std::string& value);

	void Remove(const std::string& section, const char* key);

	/// Deletes the menu INI with all changes.
	void Clear();

	/// Re-reads the menu INI from disk.
	void Load();
}

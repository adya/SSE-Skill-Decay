#include "UserSettings.h"
#include "CLIBUtil/simpleINI.hpp"

namespace Decay::UserSettings
{
	namespace
	{
		CSimpleIniA& GetIni()
		{
			static CSimpleIniA ini{ true };  // UTF-8
			return ini;
		}

		void Save()
		{
			const auto      path = GetPath();
			std::error_code error;
			std::filesystem::create_directories(path.parent_path(), error);
			if (GetIni().SaveFile(path.c_str()) < 0) {
				logger::error("Failed to save menu settings to {}", path.string());
			}
		}
	}

	std::filesystem::path GetPath()
	{
		return std::filesystem::path(R"(Data\SKSE\Plugins\SkillDecay)") / FILE_NAME;
	}

	bool Has(const std::string& section, const char* key)
	{
		return GetIni().KeyExists(section.c_str(), key);
	}

	void Set(const std::string& section, const char* key, double value)
	{
		GetIni().SetDoubleValue(section.c_str(), key, value);
		Save();
	}

	void Set(const std::string& section, const char* key, long value)
	{
		GetIni().SetLongValue(section.c_str(), key, value);
		Save();
	}

	void Set(const std::string& section, const char* key, bool value)
	{
		GetIni().SetBoolValue(section.c_str(), key, value);
		Save();
	}

	void Set(const std::string& section, const char* key, const std::string& value)
	{
		GetIni().SetValue(section.c_str(), key, value.c_str());
		Save();
	}

	void Remove(const std::string& section, const char* key)
	{
		if (GetIni().Delete(section.c_str(), key, true)) {
			Save();
		}
	}

	void Clear()
	{
		GetIni().Reset();
		std::error_code error;
		std::filesystem::remove(GetPath(), error);
		if (error) {
			logger::error("Failed to delete menu settings: {}", error.message());
		}
	}

	void Load()
	{
		GetIni().Reset();
		const auto path = GetPath();
		if (std::filesystem::exists(path) && GetIni().LoadFile(path.c_str()) < 0) {
			logger::error("Failed to read menu settings from {}", path.string());
		}
	}
}

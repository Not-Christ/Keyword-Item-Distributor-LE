#pragma once

class Settings : public REX::TSingleton<Settings>
{
public:
	void LoadSettings()
	{
		constexpr auto path = "Data\\SKSE\\Plugins\\po3_KeywordItemDistributor.ini";

		CSimpleIniA ini;
		ini.SetUnicode();
		if (ini.LoadFile(path) >= 0) {
			verboseLogging = ini.GetBoolValue("Settings", "bVerboseLogging", false);
			loadLegacyConfigs = ini.GetBoolValue("Settings", "bLoadLegacyConfigs", true);
		}
	}

	[[nodiscard]] bool ShouldEnableVerboseLogging() const noexcept { return verboseLogging; }
	[[nodiscard]] bool ShouldLoadLegacyConfigs() const noexcept { return loadLegacyConfigs; }

private:
	bool verboseLogging{ false };
	bool loadLegacyConfigs{ true };
};

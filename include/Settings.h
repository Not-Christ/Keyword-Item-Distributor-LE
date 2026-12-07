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
		}
	}

	[[nodiscard]] bool ShouldEnableVerboseLogging() const noexcept { return verboseLogging; }

private:
	bool verboseLogging{ false };
};

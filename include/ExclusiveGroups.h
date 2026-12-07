#pragma once

#include "Defs.h"

namespace ExclusiveGroups
{
	namespace INI
	{
		struct RawExclusiveGroup
		{
			std::string          name{};
			std::vector<RawForm> matchIDs{};
			std::vector<RawForm> notIDs{};
			std::string          path{};
		};

		using ExclusiveGroupsVec = std::vector<RawExclusiveGroup>;
		inline ExclusiveGroupsVec exclusiveGroups{};

		bool TryParse(const std::string& a_key, const std::string& a_value, const std::string& a_path);
	}

	using Group = std::string;
	using KeywordGroupMap = Map<RE::BGSKeyword*, Set<Group>>;
	using GroupKeywordsMap = Map<Group, Set<RE::BGSKeyword*>>;

	class Manager : public REX::TSingleton<Manager>
	{
	public:
		void LookupExclusiveGroups(INI::ExclusiveGroupsVec& rawExclusiveGroups = INI::exclusiveGroups);
		void LogExclusiveGroupsLookup();

		const Set<RE::BGSKeyword*>& MutuallyExclusiveKeywordsForKeyword(RE::BGSKeyword* a_keyword) const;
		const GroupKeywordsMap&     GetGroups() const;
		bool                        HasExclusions() const { return !mutualExclusionCache.empty(); }

	private:
		KeywordGroupMap                            linkedGroups{};
		GroupKeywordsMap                           groups{};
		Map<RE::BGSKeyword*, Set<RE::BGSKeyword*>> mutualExclusionCache{};
	};
}

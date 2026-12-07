#pragma once

#include "Data/EnumDefs.h"
#include "Data/Ranges.h"

using ExactString = std::string;

struct RawForm
{
	RawForm() = default;
	explicit RawForm(const std::string& a_str);

	[[nodiscard]] bool IsMod() const { return isMod; }
	std::string        to_string() const;
	RE::BGSKeyword*    to_keyword() const;

	RawForm GetMergedIDs() const;

	bool                       isMod{ false };
	std::optional<RE::FormID>  formID;
	std::optional<std::string> modNameOrEDID;

private:
	static bool IsMod(const std::string& a_str)
	{
		return a_str.ends_with(".esm") || a_str.ends_with(".esp");
	}
};

struct ResolvedFilter
{
	ResolvedFilter() = default;
	explicit ResolvedFilter(const RawForm& a_id, bool a_isModel = false);

	bool Valid() const { return isValid; }

	RE::TESForm* GetForm() const;
	RE::TESForm* GetDependentForm() const;

	std::string to_string() const;

	std::variant<RE::TESForm*, const RE::TESFile*, ExactString> filter{};
	std::optional<RE::FormType>                                 formType{};
	bool                                                        isValid{ false };
	bool                                                        isModel{ false };
};

template <class CharT>
struct std::formatter<RawForm, CharT> : std::formatter<std::string_view, CharT>
{
	template <class FormatContext>
	auto format(const RawForm& a_formOrEditorID, FormatContext& a_ctx) const
	{
		return std::formatter<std::string_view, CharT>::format(a_formOrEditorID.to_string(), a_ctx);
	}
};

template <class CharT>
struct std::formatter<ResolvedFilter, CharT> : std::formatter<std::string_view, CharT>
{
	template <class FormatContext>
	auto format(const ResolvedFilter& a_resolvedFilter, FormatContext& a_ctx) const
	{
		return std::formatter<std::string_view, CharT>::format(a_resolvedFilter.to_string(), a_ctx);
	}
};

#include "Data/FormData.h"

#include "RE.h"

RawForm::RawForm(const std::string& a_str)
{
	if (const auto splitID = STR::SPLIT(a_str, "~"); splitID.size() == 2) {
		formID = STR::TO_NUM<RE::FormID>(splitID[0], true);
		modNameOrEDID = splitID[1];
	} else if (STR::IS_ONLY_HEX(a_str, true)) {
		formID = STR::TO_NUM<RE::FormID>(a_str, true);
	} else {
		modNameOrEDID = a_str;
	}
	isMod = !formID && modNameOrEDID && IsMod(*modNameOrEDID);
}

std::string RawForm::to_string() const
{
	if (formID && modNameOrEDID) {
		return std::format("0x{:X}~{}", *formID, *modNameOrEDID);
	} else if (formID) {
		return std::format("0x{:X}", *formID);
	} else if (modNameOrEDID) {
		return *modNameOrEDID;
	} else {
		return std::string{};
	}
}

RawForm RawForm::GetMergedIDs() const
{
	// No-op MergeMapper on LE
	return *this;
}

RE::BGSKeyword* RawForm::to_keyword() const
{
	RE::BGSKeyword* keyword = nullptr;

	auto [mIsMod, mFormID, mModName] = GetMergedIDs();
	auto dataHandler = RE::TESDataHandler::GetSingleton();

	if (mFormID) {
		keyword = mModName ?
		              RE::LookupForm<RE::BGSKeyword>(*mFormID, *mModName) :
		              RE::TESForm::LookupByID<RE::BGSKeyword>(*mFormID);
	} else if (mModName) {
		keyword = Cache::FindKeyword(*mModName);
		if (!keyword) {
			if (keyword = RE::IFormFactory::CreateForm<RE::BGSKeyword>(); keyword) {
				// Call virtual SetFormEditorID (slot 0x33, +0xCC) rather than writing +0x14 directly:
				// interns the BSFixedString via TESV.exe AND triggers po3_Tweaks.dll's slot 0x33 hook
				// so GetFormEditorID & LookupByEditorID (0x00451B10) automatically index this keyword for SPID!
				keyword->SetFormEditorID(mModName->c_str());
				Cache::AddKeyword(dataHandler->GetFormArray<RE::BGSKeyword>(), keyword);
			}
		}
	}

	return keyword;
}

ResolvedFilter::ResolvedFilter(const RawForm& a_id, bool a_isModel) :
	isModel(a_isModel)
{
	if (isModel) {
		filter = a_id.modNameOrEDID.value_or(ExactString{});
		isValid = true;
		return;
	}

	auto [mIsMod, mFormID, mModName] = a_id.GetMergedIDs();

	if (mFormID) {
		filter = mModName ?
		             RE::LookupForm(*mFormID, *mModName) :
		             RE::TESForm::LookupByID(*mFormID);
	} else if (mModName) {
		if (mIsMod) {
			filter = RE::LookupModByName(*mModName);
		} else {
			if (auto filterForm = RE::TESForm::LookupByEditorID(*mModName)) {
				filter = filterForm;
			} else {
				if (auto keyword = Cache::FindKeyword(*mModName, true)) {
					filter = keyword;
				} else {
					filter = *mModName;
				}
			}
		}
	}

	constexpr auto is_filter_whitelisted = [](RE::TESForm* a_form) {
		switch (a_form->GetFormType()) {
		case RE::FormType::Armor:
		case RE::FormType::Weapon:
		case RE::FormType::Ammo:
		case RE::FormType::MagicEffect:
		case RE::FormType::AlchemyItem:
		case RE::FormType::Scroll:
		case RE::FormType::Location:
		case RE::FormType::Ingredient:
		case RE::FormType::Book:
		case RE::FormType::Misc:
		case RE::FormType::KeyMaster:
		case RE::FormType::SoulGem:
		case RE::FormType::Activator:
		case RE::FormType::Flora:
		case RE::FormType::Furniture:
		case RE::FormType::Race:
		case RE::FormType::TalkingActivator:
		case RE::FormType::Enchantment:
		case RE::FormType::EffectShader:
		case RE::FormType::ReferenceEffect:
		case RE::FormType::ArtObject:
		case RE::FormType::MusicType:
		case RE::FormType::Faction:
		case RE::FormType::Keyword:
		case RE::FormType::Spell:
		case RE::FormType::Projectile:
		case RE::FormType::EquipSlot:
		case RE::FormType::VoiceType:
		case RE::FormType::LeveledItem:
		case RE::FormType::Water:
		case RE::FormType::Perk:
		case RE::FormType::FormList:
			return true;
		default:
			return false;
		}
	};

	std::visit(overload{
				   [&](RE::TESForm* form) {
					   if (form) {
						   formType = form->GetFormType();
						   isValid = is_filter_whitelisted(form);
					   } else {
						   isValid = false;
					   }
				   },
				   [&](const RE::TESFile* mod) {
					   isValid = mod != nullptr;
				   },
				   [&](ExactString&) {
					   isValid = true;
				   } },
		filter);
}

RE::TESForm* ResolvedFilter::GetForm() const
{
	if (auto formPtr = std::get_if<RE::TESForm*>(&filter); formPtr) {
		return (*formPtr);
	}
	return nullptr;
}

RE::TESForm* ResolvedFilter::GetDependentForm() const
{
	if (auto form = GetForm()) {
		return form;
	}
	return nullptr;
}

std::string ResolvedFilter::to_string() const
{
	return std::visit(overload{
						  [](const RE::TESForm* a_form) {
							  if (!a_form) {
								  return std::string{};
							  }
							  if (a_form->IsDynamicForm()) {
								  return std::string(a_form->GetFormEditorID());
							  }
							  if (const auto* file = a_form->GetFile(0)) {
								  return std::format("{}~{}", a_form->GetLocalFormID(), file->fileName);
							  }
							  return std::format("0x{:X}", a_form->GetFormID());
						  },
						  [](const RE::TESFile* a_file) { return a_file ? std::string(a_file->fileName) : std::string{}; },
						  [](const ExactString& a_str) { return a_str; } },
		filter);
}

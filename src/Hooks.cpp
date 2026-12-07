#include "Hooks.h"
#include "Distribute.h"
#include "ExclusiveGroups.h"

namespace Hooks
{
	struct InitItemImpl
	{
		using OrigFn = void(__thiscall*)(RE::TESObjectBOOK*);

		static void __fastcall thunk(RE::TESObjectBOOK* a_this, void* /*edx*/)
		{
			if (func) {
				func(a_this);
			}

			if (Keyword::books) {
				Distribute::distribute(a_this, Keyword::books.GetKeywords(), ExclusiveGroups::Manager::GetSingleton()->HasExclusions());
			}
		}

		static inline OrigFn      func{ nullptr };
		static inline std::size_t idx = 0x13;
	};

	void Install()
	{
		REX::INFO("{:*^50}", "HOOKS");

		const auto orig = SKSE::WriteVFunc(
			RE::TESObjectBOOK::VTABLE_PRIMARY,
			InitItemImpl::idx,
			reinterpret_cast<std::uintptr_t>(&InitItemImpl::thunk));
		InitItemImpl::func = reinterpret_cast<InitItemImpl::OrigFn>(orig);

		REX::INFO("Installed TESObjectBOOK InitItemImpl hook (vtable=0x{:08X}, orig=0x{:08X})", RE::TESObjectBOOK::VTABLE_PRIMARY, orig);
	}
}

#include "CharacterMenuSupport.h"
#include "DecayTracker.h"
#include "Hooking.h"
#include "TintPath.h"

// Windows COM headers (pulled in transitively via VR/DirectX) define `interface` as a macro for `struct`.
#undef interface

namespace Decay::CharacterMenuSupport
{
	namespace
	{
		constexpr std::string_view MENU_NAME = "CharacterSheet";

		constexpr const char* SELECTED_ROW_PATH = "_root.CharacterSheet_mc.iCurrentSkillIndex";
		constexpr const char* ROW_KEY_PATH = "_root.CharacterSheet_mc.MenuLeftSide_mc.SkillsHolder_mc.skill{}.key";
		constexpr const char* SKILL_BAR_PATHS =
			"_root.CharacterSheet_mc.MenuLeftSide_mc.SkillDetails_mc.xpBar.#0, "
			"_root.CharacterSheet_mc.MenuLeftSide_mc.SkillDetails_mc.xpBar.#2";

		/// Tints the single skill bar according to the selected skill.
		/// The key is the menu's name of the skill, which differs from the skill ID only in casing.
		void ApplyTint(RE::GFxMovieView* movie, std::string_view key)
		{
			static const auto bar = TintPath::ParseList(SKILL_BAR_PATHS);

			// The bar is reused by all skills, so a transparent tint is applied too, to clear the previous skill's one.
			RE::GColor tint{ 0, 0, 0, 0 };
			if (const auto usage = DecayTracker::GetInstance().FindSkillUsage(key)) {
				tint = usage->IsDecaying() ? usage->GetConfig().decayTint : usage->GetConfig().normalTint;
			}

			for (const auto& path : bar) {
				path.Apply(movie, 0, tint);
			}
		}

		/// The menu belongs to another plugin, so the address of its vtable is only known from a live instance.
		/// The hook is installed once the menu opens for the first time.
		struct CharacterSheet_AdvanceMovie : RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
			/// Filled from the live menu.
			struct Target
			{
				static inline std::array<std::uintptr_t, 1> VTABLE{};
			};
			static inline constexpr std::size_t index{ 0x5 };

			/// All SKSE plugins are already loaded by the time the hook is installed.
			static bool should_install()
			{
				return REX::W32::GetModuleHandleW(L"CharacterSheet.dll") != nullptr;
			}

			explicit CharacterSheet_AdvanceMovie(hook_installer install) :
				install(install)
			{
				logger::info("Character Menu detected.");

				if (const auto ui = RE::UI::GetSingleton()) {
					ui->AddEventSink(this);
				}
			}

			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* event, RE::BSTEventSource<RE::MenuOpenCloseEvent>* source) override
			{
				if (event->opening && event->menuName == MENU_NAME) {
					if (const auto menu = RE::UI::GetSingleton()->GetMenu(event->menuName)) {
						Target::VTABLE[0] = *reinterpret_cast<std::uintptr_t*>(menu.get());
						install();
						source->RemoveEventSink(this);
					}
				}
				return RE::BSEventNotifyControl::kContinue;
			}

			static void thunk(RE::IMenu* menu, float interval, std::uint32_t currentTime)
			{
				func(menu, interval, currentTime);

				if (const auto movie = menu->uiMovie; movie) {
					RE::GFxValue selected;
					if (!movie->GetVariable(&selected, SELECTED_ROW_PATH) || !selected.IsNumber() || selected.GetNumber() < 0) {
						return;
					}

					const auto row = static_cast<int>(selected.GetNumber());
					const auto keyPath = std::format(ROW_KEY_PATH, row);

					RE::GFxValue key;
					if (!movie->GetVariable(&key, keyPath.c_str()) || !key.IsString()) {
						return;
					}

					ApplyTint(movie.get(), key.GetString());
				}
			}

			static inline void pre_hook()
			{
				logger::debug("\t\tInstalling CharacterSheet AdvanceMovie hook...");
			}

			static inline void post_hook()
			{
				logger::info("\t\t🪝Installed CharacterSheet AdvanceMovie hook.");
			}

			static inline REL::Relocation<decltype(thunk)> func;

		private:
			hook_installer install;
		};
	}

	void Register()
	{
		stl::install_hook<CharacterSheet_AdvanceMovie>();
	}
}

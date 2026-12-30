#pragma once 

namespace fairy {
	class FairySTG;

	class IGame {
	public:
		virtual ~IGame() = default;

		[[nodiscard]] virtual bool GameInit(FairySTG&) = 0;
		virtual void UpdateFrame(FairySTG&) {}
		virtual void RenderFrame(FairySTG&) {}
		virtual void GameExit(FairySTG&) {}
	};
}
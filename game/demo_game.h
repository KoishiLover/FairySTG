#pragma once

#include "../engine/fairy_stg/IGame.h"
#include "../engine/fairy_stg/fairy_stg.h"

class DemoGame final : public fairy::IGame {
public:
	bool GameInit(fairy::FairySTG&) override {
		return true;
	}

	void UpdateFrame(fairy::FairySTG& stg) override {
		stg.ObjectUpdate();
		stg.UpdateMotion();
		stg.LateUpdate();
		stg.BoundCheck();
		stg.UpdateLast();
	}

	void RenderFrame(fairy::FairySTG& stg) override {
		stg.ObjectRender();
	}
};

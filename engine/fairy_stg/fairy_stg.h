#ifndef FAIRY_STG_H
#define FAIRY_STG_H
#include "../platform/platform.h"
#include "../render/render.h"
#include "../resource/resource_manager.h"
#include "../core/input/input_system.h"
#include "../core/world/world_system.h"
#include "../core/time_system/time_system.h"
#include "../core/game_object/game_object_manager.h"

namespace fairy {
	class FairySTG {
	public:
		int run();
		bool init();
	private:
		Platform platform_;
		InputSystem inputSystem_;

		WorldSystem worldSystem_;

		Renderer renderer_{worldSystem_};

		ResourceManager resources_;

		GameObjectManager objects_;

		bool running_ = true;

		TimeSystem timeSystem_;

		void RenderFrame();

		void UpdateFrame();

	//对外接口
	public:
		
		
		//@brief 设置窗口标题
		//@param title  窗口标题
		void SetTitle(const std::string& title);

		//@brief 设置窗口大小
		//@param w 窗口的宽度,必须为大于0的整数
		//@param h 窗口的高度,必须为大于0的整数
		void SetWindowSize(int w, int h);

		//@brief 设置显示模式是否为窗口化
		//@param windowed 是否为窗口模式
		void SetWindowed(bool windowed);

		//@brief 设置窗口是否可以改变大小
		//@param resizable 是否可以改变大小
		void SetResizable(bool resizable);

		/*
		@brief 设置窗口的逻辑分辨率
		@param w 逻辑分辨率的宽,大于0的整数
		@param h 逻辑分辨率的高,大于0的整数
		@warning 不可以在渲染时调用此函数
		*/
		void SetResolution(int w, int h);

		/*
		* @brief 设置清屏颜色 
		* @param color 清屏颜色
		* @note Color的ARGB分量范围[0,255]
		*/
		void SetClearColor(Color color);

		/**
		 * @brief 设置垂直同步，默认关闭。
		 * @param enabled 是否开启垂直同步。
		 * @note 在初始化前或两帧之间调用。
		 */
		void SetVSync(bool enabled);

		/// @brief 设置主循环帧率上限，默认 60，传入 0 取消限帧。
		void SetFPS(int targetFps);

		/// @brief 返回实测主循环帧率，完成首次统计前返回 0。
		double GetFPS() const noexcept;

		/// @brief 按键在当前帧处于按下状态时返回 true。
		[[nodiscard]] bool GetKeyState(KeyCode key) const noexcept;

		/// @brief 仅在按键从松开变为按下的这一帧返回 true。
		[[nodiscard]] bool GetKeyDown(KeyCode key) const noexcept;

		/// @brief 仅在按键从按下变为松开的这一帧返回 true。
		[[nodiscard]] bool GetKeyUp(KeyCode key) const noexcept;

	public:
		static FairySTG& instance() {
			static FairySTG instance;
			return instance;
		}

		FairySTG(const FairySTG&) = delete;
		FairySTG& operator= (const FairySTG&) = delete;

		FairySTG(FairySTG&&) = delete;
		FairySTG& operator= (FairySTG&&) = delete;
	private:

		bool initialized_ = false;

		FairySTG() = default;
		~FairySTG() = default;
	};
}

#endif

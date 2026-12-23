#ifndef FAIRY_STG_H
#define FAIRY_STG_H
#include "../platform/platform.h"
#include "../render/render.h"
#include "../resource/resource_manager.h"
#include "../core/input/input_system.h"
#include "../core/world/world_system.h"
#include "../core/time_system/time_system.h"
#include "../core/game_object/game_object_manager.h"
#include "../audio/audio_system.h"

namespace fairy {
	class FairySTG {
	public:
		int run();
		bool init();
	private:
		Platform platform_;

		InputSystem inputSystem_;

		AudioSystem audioSystem_;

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

		/// <summary>
		/// 从指定路径加载音效
		/// </summary>
		/// <param name="se">音效名称</param>
		/// <param name="path">UTF-8 编码的资源路径</param>
		void LoadSE(const std::string& se, const std::string& path);

		/// <summary>
		/// 播放已加载的音效资源
		/// </summary>
		/// <param name="se">要播放的音效</param>
		/// <param name="volume">音量，默认为0.3,范围为[0.0,1.0]</param>
		/// <param name="pan">声像，范围为[-1.0,1.0]</param>
		void PlaySE(const std::string& se, float volume = 0.3, float pan = 0.0);

		/// <summary>立即停止指定音效，并取消它尚未执行的播放请求。</summary>
		/// <param name="se">音效名称</param>
		void StopSE(const std::string& se);

		/// @brief 暂停指定音效，尚未播放的请求会保留到恢复时。
		void PauseSE(const std::string& se);

		/// @brief 恢复单独暂停的音效。全部音效暂停期间不生效。
		void ResumeSE(const std::string& se);

		/// @brief 待播放请求优先返回 Pending，未加载的音效返回 Stopped。
		[[nodiscard]] SoundState GetSEState(const std::string& se) const;

		/// @brief 加载背景音乐。同名音乐复用首次加载成功的资源。
		/// @param bgm 音乐名称。
		/// @param path UTF-8 编码的音频文件路径。
		/// @param loopStart 循环起点（秒）。
		/// @param loopEnd 循环终点（秒），不含终点。起止时间均为 0 时沿用解码器的循环设置，无循环标签时循环整曲。
		/// @param predecode 为 true 时在加载时完整解码，默认在播放时解码。
		void LoadBGM(const std::string& bgm, const std::string& path,
		             double loopStart = 0.0, double loopEnd = 0.0, bool predecode = false);

		/// @brief 从指定秒数开始播放或重播，后续循环沿用加载时的区间。
		void PlayBGM(const std::string& bgm, double startSeconds = 0.0);

		/// @brief 立即停止指定音乐。
		void StopBGM(const std::string& bgm);

		/// @brief 暂停指定音乐并保留播放进度。
		void PauseBGM(const std::string& bgm);

		/// @brief 从暂停位置继续播放，已停止的音乐保持停止。
		void ResumeBGM(const std::string& bgm);

		/// @brief 设置指定音乐的音量，范围为 [0, 1]，0 表示静音。
		void SetBGMVolume(const std::string& bgm, float volume);

		/// @brief 查询音乐的播放状态，未加载的音乐返回 Stopped。
		[[nodiscard]] MusicState GetBGMState(const std::string& bgm) const;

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
		~FairySTG();
	};
}

#endif

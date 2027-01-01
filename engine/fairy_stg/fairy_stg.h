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
#include"../core/game_object/object_ref.hpp"

#include<cstdint>

namespace fairy {
	class IGame;

	class FairySTG {
	public:
		int run(IGame& game);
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

	//对外接口
	public:
		/// @brief 创建一个GameObject，创建失败返回nullptr
		[[nodiscard]] ObjectRef NewObject(const ObjectClass* objectClass = nullptr);

		/// <summary>
		/// @brief 通过句柄返回一个对象
		/// </summary>
		/// <param name="id"> 对象句柄 </param>
		/// <returns> 持有该句柄的对象 </returns>
		[[nodiscard]] ObjectRef GetObject(GameObjectID id) noexcept;
		
		/// <summary>
		/// 判断一个游戏对象是否有效
		/// </summary>
		/// <param name="obj">游戏对象</param>
		/// <returns>true代表有效,false代表游戏对象无效</returns>
		[[nodiscard]] bool IsValid(const ObjectRef& obj) const noexcept;

		[[nodiscard]] std::size_t GetObjectCount() const noexcept;

		/// <summary>
		/// 将指定对象的状态设为Dead，触发kill回调函数
		/// </summary>
		/// <param name="obj"></param>
		void KillObject(const ObjectRef& obj);
		
		/// <summary>
		/// 将指定对象的状态设为Delete,触发Delete回调函数
		/// </summary>
		/// <param name="obj"></param>
		void DeleteObject(const ObjectRef& obj);

		/// <summary>
		/// 将指定对象的状态从Dead变回Active
		/// </summary>
		/// <param name="obj"></param>
		void ReviveObject(const ObjectRef& obj);

		/// <summary>
		/// 设置对象所属的碰撞组
		/// </summary>
		/// <param name="obj">需要设置碰撞组的对象</param>
		/// <param name="group">所属碰撞组</param>
		void SetObjectGroup(const ObjectRef& obj, int group);

		/// <summary>
		/// 设置对象所属的图层
		/// </summary>
		/// <param name="obj">需要设置图层的对象</param>
		/// <param name="layer">图层</param>
		void SetObjectLayer(const ObjectRef& obj, double layer);

		/// <summary>
		/// 设置世界的边界
		/// </summary>
		/// <param name="left">左边界</param>
		/// <param name="right"><右边界/param>
		/// <param name="top">顶部</param>
		/// <param name="bottom">底部</param>
		void SetBound(double left, double right, double bottom, double top);

		/// <summary>
		/// 立即回收所有对象(不触发Kill和Delete回调)
		/// </summary>
		void ClearObject() noexcept;

		/// @brief 按更新顺序调用对象的 onUpdate 回调。
		void ObjectUpdate();

		/// @brief 按速度、加速度和角速度更新对象的运动。
		void UpdateMotion();

		/// @brief 调用对象的 onLateUpdate 回调，通常在 UpdateMotion() 后执行。
		void LateUpdate();

		/// @brief 检测两组对象的碰撞，仅向 groupA 中的对象分发 onTrigger。
		/// @param groupA 接收回调的组号（0～15）。
		/// @param groupB 被检测的组号（0～15）。同组检测时跳过自身，按方向分别配对。
		/// @note 组号越界时跳过检测。请勿在碰撞回调中再次调用 CollisionCheck() 或 UpdateLast()。
		void CollisionCheck(int groupA, int groupB);

		/// @brief 检查启用边界检测的对象，将出界对象标记为待删除。
		void BoundCheck();

		/// @brief 记录对象位置、递增计时器并回收待删除对象。
		/// @note 每个逻辑帧结束时调用一次，请勿在对象遍历或碰撞回调中调用。
		void UpdateLast();

		/// @brief 在 IGame::RenderFrame 中按图层绘制对象，优先调用对象的 onRender。
		void ObjectRender();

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

		/// <summary>
		/// 从文件加载纹理
		/// </summary>
		/// <param name="name">纹理资源名称</param>
		/// <param name="path">纹理资源路径</param>
		void LoadTexture(const std::string& name, const std::string& path);

		/// <summary>
		/// 将纹理加载成图片（整张纹理）
		/// </summary>
		/// <param name="tex">纹理资源名称</param>
		/// <param name="img">图像资源名称</param>
		void LoadSprite(const std::string& tex, const std::string& img);

		/// <summary>
		/// 从纹理加载图片资源
		/// </summary>
		/// <param name="tex">纹理资源名称</param>
		/// <param name="img">图像资源名称</param>
		/// <param name="x">图像相对纹理左上角的x坐标</param>
		/// <param name="y">图像相对纹理左上角的y坐标</param>
		/// <param name="w">图像的宽</param>
		/// <param name="h">图像的高</param>
		void LoadSprite(const std::string& tex, const std::string& img, float x, float y, float w, float h);

		/// <summary>
		/// 获取图像资源
		/// </summary>
		/// <param name="name">图像资源名称</param>
		/// <returns></returns>
		[[nodiscard]] const Sprite* GetSprite(const std::string& name)const;

		/// <summary>
		/// 设置图像的混合模式
		/// </summary>
		/// <param name="name">图像名称</param>
		/// <param name="mode">混合模式</param>
		/// <param name="color">RGB颜色</param>
		void SetSpriteState(const std::string& name, BlendMode mode, Color color);

		/// <summary>
		/// 以指定参数渲染一张图片
		/// </summary>
		/// <param name="name">图像资源</param>
		/// <param name="x">图像中心x坐标</param>
		/// <param name="y">图像中心y坐标</param>
		/// <param name="rot">旋转角度（角度制）</param>
		/// <param name="scaleX">横向缩放</param>
		/// <param name="scaleY">纵向缩放</param>
		void Render(const std::string& name, float x, float y, float rot, float scaleX, float scaleY);

		void Render(const std::string& name, float x, float y, float rot = 0.0, float scale = 1.0);

		/// <summary>
		/// 注册或替换世界坐标系
		/// </summary>
		/// <param name="id">坐标系编号，范围为0~7</param>
		/// <param name="originX">原点相对于画布左下角的横坐标</param>
		/// <param name="originY">原点相对于画布左下角的纵坐标</param>
		void AddWorld(int id, float originX = 0.0f, float originY = 0.0f);

		/// <summary>
		/// 设置当前世界坐标系
		/// </summary>
		/// <param name="id">坐标系编号，-1表示默认坐标系</param>
		void SetWorld(int id);

		/// <summary>
		/// 获取当前世界坐标系
		/// </summary>
		/// <returns></returns>
		[[nodiscard]] World GetCurrentWorld() const noexcept;

		/// <summary>
		/// 从纹理加载一段动画资源
		/// </summary>
		/// <param name="tex">纹理名称</param>
		/// <param name="name">动画名称</param>
		/// <param name="x">动画第一帧相对纹理左上角的x坐标</param>
		/// <param name="y">动画第一帧相对纹理左上角的y坐标</param>
		/// <param name="w">动画帧宽度</param>
		/// <param name="h">动画帧高度</param>
		/// <param name="columns">动画列数</param>
		/// <param name="rows">动画行数</param>
		/// <param name="interval">动画帧间隔</param>
		void LoadAnimation(
			const std::string& tex,
			const std::string& name,
			float x,
			float y,
			float w,
			float h,
			std::uint32_t columns,
			std::uint32_t rows,
			std::uint32_t interval
		);

		/// <summary>
		/// 获取动画资源
		/// </summary>
		/// <param name="name">动画资源名称</param>
		/// <returns></returns>
		[[nodiscard]]
		const Animation* GetAnimation(const std::string& name) const;

		/// <summary>
		/// 设置动画资源的混合模式
		/// </summary>
		/// <param name="name">动画资源</param>
		/// <param name="mode">混合模式</param>
		/// <param name="color">颜色</param>
		void SetAnimationState(const std::string& name, BlendMode mode = BlendMode::Alpha, Color color = {});

		/// <summary>
		/// 绘制动画
		/// </summary>
		/// <param name="name"></param>
		/// <param name="tick"></param>
		/// <param name="x"></param>
		/// <param name="y"></param>
		/// <param name="rot"></param>
		/// <param name="scaleX"></param>
		/// <param name="scaleY"></param>
		void RenderAnimation(
			const std::string& name,
			std::uint64_t tick,
			float x,
			float y,
			float rot,
			float scaleX,
			float scaleY
		);

		void RenderAnimation(
			const std::string& name,
			std::uint64_t tick,
			float x,
			float y,
			float rot,
			float scale
		);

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

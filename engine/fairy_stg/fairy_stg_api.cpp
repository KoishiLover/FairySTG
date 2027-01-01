#include "fairy_stg.h"
#include "../core/log/log_system.h"
#include"../resource/texture/sprite.h"
#include"../resource/texture/animation.h"

namespace fairy {
	ObjectRef FairySTG::NewObject(const ObjectClass* objectClass) {
		ObjectRef obj(objects_.create(objectClass));
		
		if (!obj) {
			defaultLogger().error("调用函数 FairySTG.NewObject 时失败");
		}

		return obj;
	}

	ObjectRef FairySTG::GetObject(GameObjectID id) noexcept {
		auto* obj = objects_.get(id); 

		return ObjectRef(obj);
	}

	bool FairySTG::IsValid(const ObjectRef& obj) const noexcept {
		const auto* ptr = obj.object();
		return ptr && objects_.get(obj.id()) == ptr;
	}

	void FairySTG::KillObject(const ObjectRef& obj)  {
		if (!IsValid(obj) || !objects_.kill(obj.id())) {
			defaultLogger().error("调用函数 FairySTG.KillObject 时失败，ID = {}", obj.id().value);
		}
	}

	void FairySTG::DeleteObject(const ObjectRef& obj) {
		if (!IsValid(obj) || !objects_.del(obj.id())) {
			defaultLogger().error("调用函数 FairySTG.DeleteObject 时失败，ID = {}", obj.id().value);
		}
	}

	void FairySTG::ReviveObject(const ObjectRef& obj) {
		if (!IsValid(obj) || !objects_.revive(obj.id())) {
			defaultLogger().error("调用函数 FairySTG.ReviveObject 时失败，ID = {}", obj.id().value);
		}
	}

	void FairySTG::SetObjectGroup(const ObjectRef& obj, int group) {
		if (!IsValid(obj) || !objects_.setGroup(obj.id(), group)) {
			defaultLogger().error("调用函数 FairySTG.SetObjectGroup 时失败,object ID:{}, group:{}", obj.id().value, group);
		}
	}

	void FairySTG::SetObjectLayer(const ObjectRef& obj, double layer) {
		if (!IsValid(obj) || !objects_.setLayer(obj.id(), layer)) {
			defaultLogger().error("调用函数 FairySTG.SetObjectLayer 时失败,object ID:{}, layer:{}", obj.id().value, layer);
		}
	}

	void FairySTG::SetBound(double left, double right, double bottom, double top) {
		if (!objects_.setBound(left,right,bottom,top)) {
			defaultLogger().error("调用函数 FairySTG.SetBound 时失败; left:{},right:{},bottom:{},top:{}",left,right,bottom,top);
		}
	}

	std::size_t FairySTG::GetObjectCount() const noexcept {
		return objects_.size();
	}

	void FairySTG::ClearObject()noexcept {
		objects_.clear();
	}

	void FairySTG::ObjectUpdate() {
		objects_.update();
	}

	void FairySTG::UpdateMotion() {
		objects_.updateMotion();
	}

	void FairySTG::LateUpdate() {
		objects_.lateUpdate();
	}

	void FairySTG::CollisionCheck(int groupA, int groupB) {
		objects_.collisionCheck(groupA, groupB);
	}

	void FairySTG::BoundCheck() {
		objects_.boundCheck();
	}

	void FairySTG::UpdateLast() {
		objects_.updateLast();
	}

	void FairySTG::ObjectRender() {
		objects_.render([this](const GameObject& obj) {
			if (!obj.img)
				return;

			const Sprite* sprite = nullptr;

			switch (obj.img->type()) {
			case RenderResourceType::Sprite: {
				sprite = static_cast<const Sprite*>(obj.img);
				break;
			}

			case RenderResourceType::Animation: {
				const auto& animation = static_cast<const Animation&>(*obj.img);
				// UpdateLast 已递增计时器，动画帧从 0 开始。
				const auto tick = obj.ani_timer == 0 ? 0 : obj.ani_timer - 1;
				sprite = &animation.frame(tick);
				break;
			}

			default:
				return;
			}

			renderer_.drawSprite(
				*sprite,
				static_cast<float>(obj.x),
				static_cast<float>(obj.y),
				static_cast<float>(obj.rot),
				static_cast<float>(obj.hscale),
				static_cast<float>(obj.vscale)
			);

		});
	}

	void FairySTG::SetTitle(const std::string& title) {
		bool ok =  platform_.setTitle(title);
	}

	void FairySTG::SetWindowSize(const int w, const int h) {
		bool ok = platform_.setWindowSize(w, h);
	}

	void FairySTG::SetWindowed(bool windowed) {
		bool ok = platform_.setWindowed(windowed);
	}

	void FairySTG::SetResizable(bool resizable) {
		bool ok = platform_.setResizable(resizable);
	}

	void FairySTG::SetResolution(int w, int h) {
		bool ok = renderer_.setResolution(w, h);
	}

	void FairySTG::SetClearColor(Color color) {
		renderer_.setClearColor(color);
	}

	void FairySTG::SetVSync(bool enabled) {
		renderer_.setVSync(enabled);
	}

	void FairySTG::SetFPS(int targetFps) {
		timeSystem_.setFps(targetFps);
	}

	double FairySTG::GetFPS() const noexcept {
		return timeSystem_.fps();
	}

	bool FairySTG::GetKeyState(KeyCode key) const noexcept {
		return inputSystem_.getKeyState(key);
	}

	bool FairySTG::GetKeyDown(KeyCode key) const noexcept {
		return inputSystem_.getKeyDown(key);
	}

	bool FairySTG::GetKeyUp(KeyCode key) const noexcept {
		return inputSystem_.getKeyUp(key);
	}

	void FairySTG::LoadSE(const std::string& se, const std::string& path) {
		if (!resources_.loadSound(audioSystem_.mixer(), se, path)) {

		}
	}

	void FairySTG::PlaySE(const std::string& se, float volume, float pan) {
		auto* sound = resources_.findSound(se);
		if (!sound || !audioSystem_.playSound(*sound,volume,pan)) {

		}
	}

	void FairySTG::StopSE(const std::string& se) {
		if (auto* sound = resources_.findSound(se)) {
			audioSystem_.stopSound(*sound);
		}
	}

	void FairySTG::PauseSE(const std::string& se) {
		if (auto* sound = resources_.findSound(se)) {
			audioSystem_.pauseSound(*sound);
		}
	}

	void FairySTG::ResumeSE(const std::string& se) {
		if (auto* sound = resources_.findSound(se)) {
			audioSystem_.resumeSound(*sound);
		}
	}

	SoundState FairySTG::GetSEState(const std::string& se) const {
		const auto* sound = resources_.findSound(se);
		return sound ? sound->state() : SoundState::Stopped;
	}

	void FairySTG::LoadBGM(const std::string& bgm, const std::string& path,
	                       double loopStart, double loopEnd, bool predecode) {
		resources_.loadMusic(audioSystem_.mixer(), bgm, path, loopStart, loopEnd, predecode);
	}

	void FairySTG::PlayBGM(const std::string& bgm, double startSeconds) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->play(startSeconds);
		}
	}

	void FairySTG::StopBGM(const std::string& bgm) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->stop();
		}
	}

	void FairySTG::PauseBGM(const std::string& bgm) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->pause();
		}
	}

	void FairySTG::ResumeBGM(const std::string& bgm) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->resume();
		}
	}

	void FairySTG::SetBGMVolume(const std::string& bgm, float volume) {
		if (auto* music = resources_.findMusic(bgm)) {
			music->setVolume(volume);
		}
	}

	MusicState FairySTG::GetBGMState(const std::string& bgm) const {
		const auto* music = resources_.findMusic(bgm);
		return music ? music->state() : MusicState::Stopped;
	}

	void FairySTG::LoadTexture(const std::string& name, const std::string& path) {
		auto* device = renderer_.device();

		if (!resources_.loadTexture(device,name, path)) {
			defaultLogger().error("调用函数 FairySTG.LoadTexture 时出错，tex:{},path:{}", name, path);
		}
	}

	void FairySTG::LoadSprite(const std::string& tex, const std::string& img) {
		if (!resources_.loadSprite(tex, img)) {
			defaultLogger().error("调用函数 FairySTG.LoadImage 时出错，tex:{},img:{}", tex, img);
		}
	}

	void FairySTG::LoadSprite(const std::string& tex, const std::string& img, float x, float y, float w, float h) {
		if (!resources_.loadSprite(tex, img,x,y,w,h)) {
			defaultLogger().error("调用函数 FairySTG.LoadImage 时出错，tex:{},img:{},x:{},y:{},w:{},h:{}", tex, img,x,y,w,h);
		}
	}

	[[nodiscard]] const Sprite* FairySTG::GetSprite(const std::string& name)const {
		return resources_.findSprite(name);
	}

	void FairySTG::SetSpriteState(const std::string& name, BlendMode mode, Color color) {
		if (mode < BlendMode::Alpha || mode >= BlendMode::Count) {
			defaultLogger().error("调用函数 FairySTG.SetSpriteState 失败,混合模式: {} 无效", static_cast<int>(mode));
			return;
		}

		if (!resources_.setSpriteState(name, mode, color)) {
			defaultLogger().error("调用函数 FairySTG.SetSpriteState 失败,未找到图像资源: {} ", name);
		}
	}

	void FairySTG::Render(const std::string& name, float x, float y, float rot, float scaleX, float scaleY) {
		const auto* sprite = GetSprite(name);

		if (!sprite) {
			defaultLogger().error("调用函数 FairySTG.Render 时失败,图像资源:{}未找到", name);
			return;
		}

		renderer_.drawSprite(*sprite, x, y, rot, scaleX, scaleY);
	}

	void FairySTG::Render(const std::string& name, float x, float y, float rot, float scale) {
		Render(name, x, y, rot, scale, scale);
	}

	void FairySTG::AddWorld(int id, float originX , float originY) {
		if (!worldSystem_.AddWorld(id, { .originalX = originX,.originalY = originY })) {
			defaultLogger().error("调用函数 FairySTG.AddWorld 时失败,坐标系编号:{}无效",id);
		}
	}

	void FairySTG::SetWorld(int id) {
		if (!worldSystem_.SetWorld(id)) {
			defaultLogger().error("调用函数 FairySTG.SetWorld 时失败,坐标系编号:{}无效或未注册", id);
		}
	}

	/// <returns></returns>
	[[nodiscard]] World FairySTG::GetCurrentWorld() const noexcept {
		return worldSystem_.CurrentWorld();
	}

	void FairySTG::LoadAnimation(
		const std::string& tex,
		const std::string& name,
		float x,
		float y,
		float w,
		float h,
		std::uint32_t columns,
		std::uint32_t rows,
		std::uint32_t interval
	) {
		if (!resources_.loadAnimation(tex, name, { .x = x,.y = y,.w = w,.h = h }, columns, rows, interval)) {
			defaultLogger().error(
				"调用函数 FairySTG::{}() 时失败，纹理“{}”，动画“{}”，首帧（x：{}，y：{}，w：{}，h：{}），列数：{}，行数：{}，间隔：{}",
				__func__,tex,name,x,y,w,h,columns,rows,interval
			);
		}
	}

	const Animation* FairySTG::GetAnimation(const std::string& name)const  {
		return resources_.findAnimation(name);
	}

	void FairySTG::SetAnimationState(const std::string& name, BlendMode mode, Color color) {
		if (mode < BlendMode::Alpha || mode >= BlendMode::Count) {
			defaultLogger().error(
				"调用函数 FairySTG::{}()时失败，动画“{}”,混合模式“{}”无效",
				__func__, name, static_cast<int>(mode)
			);
			return;
		}

		if (!resources_.setAnimationState(name,mode,color)) {
			defaultLogger().error(
				"调用函数 FairySTG::{}()时失败，动画“{}”未找到",
				__func__, name
			);
		}
	}
	void FairySTG::RenderAnimation(
		const std::string& name,
		std::uint64_t tick,
		float x,
		float y,
		float rot,
		float scaleX,
		float scaleY
	) {
		const auto* animation = GetAnimation(name);

		if (!animation) {
			defaultLogger().error("调用 FairySTG::{}()失败，未找到动画“{}”", __func__, name);
			return;
		}

		renderer_.drawSprite(animation->frame(tick), x, y, rot, scaleX, scaleY);
	}

	void FairySTG::RenderAnimation(
		const std::string& name,
		std::uint64_t tick,
		float x,
		float y,
		float rot,
		float scale
	) {
		RenderAnimation(name, tick, x, y, rot, scale, scale);
	}
}

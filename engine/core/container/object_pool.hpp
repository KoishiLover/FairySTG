#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace fairy {

	/// @brief 对象池句柄，用槽位索引和版本号标识一次分配。
	/// @tparam T 对象类型，用于在编译期区分不同类型的句柄。
	/// @note 句柄只应交给分配它的池使用，同类型的不同池可能产生相同的句柄。
	template<typename T>
	struct ObjectID {
		std::uint32_t index = 0;      ///< 槽位索引，从 0 开始。
		std::uint32_t generation = 0; ///< 槽位版本号，0 表示无效句柄。

		bool operator==(const ObjectID&) const = default;
	};

	/// @brief 固定容量对象池，通过空闲索引栈在 O(1) 时间内分配和回收槽位。
	/// @tparam T 可默认构造的对象类型。建池时一次性构造全部对象。
	/// @tparam N 槽位总数，须在 1 到 UINT32_MAX 之间。
	/// @note 对象随池一起销毁。调用方负责在回收前清理资源，复用时重置对象状态。
	template<typename T, std::size_t N>
	class ObjectPool {
		static_assert(N > 0);
		static_assert(N <= UINT32_MAX);

	public:
		ObjectPool() {
			generations_.fill(1);
			clear();
		}

		// 保持槽位地址稳定，避免对象之间的指针仍指向旧存储。
		ObjectPool(const ObjectPool&) = delete;
		ObjectPool& operator=(const ObjectPool&) = delete;
		ObjectPool(ObjectPool&&) = delete;
		ObjectPool& operator=(ObjectPool&&) = delete;

		/// @brief 返回当前已分配的槽位数。
		[[nodiscard]] std::size_t size() const noexcept {
			return N - freeCount_;
		}

		/// @brief 返回池的固定容量。
		[[nodiscard]] static constexpr std::size_t capacity() noexcept {
			return N;
		}

		/// @brief 所有槽位都空闲时返回 true。
		[[nodiscard]] bool empty() const noexcept {
			return freeCount_ == N;
		}

		/// @brief 所有槽位都已分配时返回 true。
		[[nodiscard]] bool full() const noexcept {
			return freeCount_ == 0;
		}

		/// @brief 从空闲索引栈中取出一个槽位，保留其中已有的对象数据。
		/// @param[out] out 成功时写入新句柄，池满时写入无效句柄。
		/// @return 分配成功时返回 true，池满时返回 false。
		[[nodiscard]] bool alloc(ObjectID<T>& out) noexcept {
			if (full()) {
				out = {};
				return false;
			}

			const auto i = free_[--freeCount_];
			used_[i] = true;
			out = { i, generations_[i] };
			return true;
		}

		/// @brief 检查索引是否在范围内、槽位是否已分配以及版本号是否匹配。
		[[nodiscard]] bool isValid(ObjectID<T> id) const noexcept {
			return id.index < N
				&& used_[id.index]
				&& generations_[id.index] == id.generation;
		}

		/// @brief 获取可写对象，句柄无效时返回 nullptr。
		/// @warning 槽位回收后请丢弃旧指针。跨帧引用应保存句柄并重新调用 get()。
		[[nodiscard]] T* get(ObjectID<T> id) noexcept {
			return isValid(id) ? &objects_[id.index] : nullptr;
		}

		/// @brief 获取只读对象，句柄无效时返回 nullptr。
		[[nodiscard]] const T* get(ObjectID<T> id) const noexcept {
			return isValid(id) ? &objects_[id.index] : nullptr;
		}

		/// @brief 回收槽位并使旧句柄失效。下次分配会优先复用该槽位。
		/// @return 回收成功时返回 true，句柄无效或重复回收时返回 false。
		[[nodiscard]] bool free(ObjectID<T> id) noexcept {
			if (!isValid(id)) {
				return false;
			}

			invalidate(id.index);
			free_[freeCount_++] = id.index;
			return true;
		}

		/// @brief 在 O(N) 时间内回收全部槽位，使所有已分配的句柄失效。
		/// @note 保留各槽位的版本历史，避免清空后重新分配出相同的句柄。
		void clear() noexcept {
			for (std::size_t i = 0; i < N; ++i) {
				if (used_[i]) {
					invalidate(i);
				}

				// 倒序入栈，使清空后的分配顺序从索引 0 开始。
				free_[i] = static_cast<std::uint32_t>(N - 1 - i);
			}
			freeCount_ = N;
		}

	private:
		// free_[0, freeCount_) 是栈的有效区间，最后一项是栈顶。
		std::size_t freeCount_ = N;
		std::array<std::uint32_t, N> free_{};

		// 以下三个数组使用相同的槽位索引。
		std::array<bool, N> used_{};
		std::array<std::uint32_t, N> generations_{};
		std::array<T, N> objects_{};

		// 调用方已确认槽位在用。版本号回绕时跳过保留值 0。
		void invalidate(std::size_t i) noexcept {
			used_[i] = false;
			if (++generations_[i] == 0) {
				generations_[i] = 1;
			}
		}
	};
}

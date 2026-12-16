#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace fairy {

	/// 高 48 位为池内递增的 UID，低 16 位为槽位索引。UID 0 保留给无效句柄。
	/// 句柄只在分配它的对象池内有效，同类型的不同池可能生成相同的值。
	template<typename T>
	struct ObjectID {
		static constexpr unsigned INDEX_BITS = 16;

		static constexpr std::uint64_t INDEX_MASK = (1ULL << INDEX_BITS) - 1;

		static constexpr std::uint64_t MAX_UID = UINT64_MAX >> INDEX_BITS;

		std::uint64_t value = 0;

		[[nodiscard]] static constexpr ObjectID make(std::size_t index, std::uint64_t uid) noexcept {
			if (index > INDEX_MASK || uid == 0 || uid > MAX_UID) {
				return {};
			}

			return { (uid << INDEX_BITS) | index };
		}

		[[nodiscard]] constexpr std::uint16_t index() const noexcept {
			return static_cast<std::uint16_t>(value & INDEX_MASK);
		}

		[[nodiscard]] constexpr std::uint64_t uid() const noexcept {
			return value >> INDEX_BITS;
		}

		bool operator==(const ObjectID&) const = default;
	};

	/// 固定容量对象池，最多容纳 65536 个槽位。复用槽位时由调用方重置对象数据。
	template<typename T, std::size_t N>
	class ObjectPool {
		static_assert(N > 0);
		static_assert(N <= ObjectID<T>::INDEX_MASK + 1);

	public:
		ObjectPool() {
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
		/// @param[out] out 成功时写入新句柄，失败时写入无效句柄。
		/// @return 池满或 UID 已耗尽时返回 false，不复用之前的 UID。
		[[nodiscard]] bool alloc(ObjectID<T>& out) noexcept {
			if (full() || nextUID_ > ObjectID<T>::MAX_UID) {
				out = {};
				return false;
			}

			const auto i = free_[--freeCount_];
			out = ObjectID<T>::make(i, nextUID_++);
			ids_[i] = out;
			return true;
		}

		/// @brief 仅当句柄与槽位当前的非空句柄一致时有效。
		[[nodiscard]] bool isValid(ObjectID<T> id) const noexcept {
			return id.value != 0 && id.index() < N && ids_[id.index()] == id;
		}

		/// @brief 获取可写对象，句柄无效时返回 nullptr。
		/// @warning 槽位回收后请丢弃旧指针。跨帧引用应保存句柄并重新调用 get()。
		[[nodiscard]] T* get(ObjectID<T> id) noexcept {
			return isValid(id) ? &objects_[id.index()] : nullptr;
		}

		/// @brief 获取只读对象，句柄无效时返回 nullptr。
		[[nodiscard]] const T* get(ObjectID<T> id) const noexcept {
			return isValid(id) ? &objects_[id.index()] : nullptr;
		}

		/// @brief 回收槽位并使旧句柄失效。下次分配会优先复用该槽位。
		/// @return 回收成功时返回 true，句柄无效或重复回收时返回 false。
		[[nodiscard]] bool free(ObjectID<T> id) noexcept {
			if (!isValid(id)) {
				return false;
			}

			ids_[id.index()] = {};
			free_[freeCount_++] = id.index();
			return true;
		}

		/// @brief 在 O(N) 时间内回收全部槽位，使所有已分配的句柄失效。
		/// @note 保留 nextUID_，避免清空后重新分配出相同的句柄。
		void clear() noexcept {
			ids_.fill({});
			for (std::size_t i = 0; i < N; ++i) {
				// 倒序入栈，使清空后的分配顺序从索引 0 开始。
				free_[i] = static_cast<std::uint16_t>(N - 1 - i);
			}
			freeCount_ = N;
		}

	private:
		// 索引最大为 65535，空闲槽位的数量可达 65536。
		std::size_t freeCount_ = N;
		std::uint64_t nextUID_ = 1;
		std::array<std::uint16_t, N> free_{};

		// 空闲槽位的句柄为零，对象存储在整个池的生命周期内保持稳定。
		std::array<ObjectID<T>, N> ids_{};
		std::array<T, N> objects_{};
	};
}

#pragma once

namespace fairy {

	template<typename T,T* T::* Prev, T* T::* Next>
	class IntrusiveList {
	public:
		IntrusiveList() = default;

		IntrusiveList(const IntrusiveList&) = delete;
		IntrusiveList& operator=(const IntrusiveList&) = delete;
		IntrusiveList(IntrusiveList&&) = delete;
		IntrusiveList& operator=(IntrusiveList&&) = delete;

		[[nodiscard]] bool empty() const noexcept {
			return head_ == nullptr;
		}

		[[nodiscard]] T* first() noexcept {
			return head_;
		}

		[[nodiscard]] T* last() noexcept {
			return tail_;
		}

		[[nodiscard]] const T* first() const noexcept {
			return head_;
		}

		[[nodiscard]] const T* last() const noexcept {
			return tail_;
		}

		void append(T& obj) noexcept {
			obj.*Prev = tail_;
			obj.*Next = nullptr;

			if (tail_) {
				tail_->*Next = &obj;
			}
			else {
				head_ = &obj;
			}
			tail_ = &obj;
		}

		T* remove(T& obj) noexcept {
			T* prev = obj.*Prev;
			T* next = obj.*Next;

			if (prev) {
				prev->*Next = next;
			}
			else {
				head_ = next;
			}

			if (next) {
				next->*Prev = prev;
			}
			else {
				tail_ = prev;
			}

			obj.*Prev = nullptr;
			obj.*Next = nullptr;

			return next;
		}

		void clear() noexcept {
			while (head_) {
				remove(*head_);
			}
		}

	private:
		T* head_ = nullptr;
		T* tail_ = nullptr;
	};
}
#pragma once
#include <cassert>
#include <type_traits>
#pragma warning(disable: 6011) // null 아니니까 닥쳐라 좀

#include "Utility.h"

// 기존 map 코드 단순화 시켜서 써먹어 보자
using key_type = int;
using value_type = int;
using compare_type = std::less<key_type>;

//template <typename key_type, typename value_type, typename Compare = std::less<key_type>>
class red_black_tree
{
public:
	struct pair
	{
	public:
		pair() = default;
		pair(const pair&) = default;
		pair(pair&&) noexcept = default;
		~pair() = default;

	public:
		pair& operator= (const pair&) = default;
		pair& operator= (pair&&) = default;
		template <typename U1, typename U2>
			requires std::constructible_from<key_type, U1&&>&& std::constructible_from<value_type, U2&&>
		explicit(!std::convertible_to<U1&&, key_type> || !std::convertible_to<U2&&, value_type>) pair(U1&& key, U2&& value)
			noexcept(noexcept(key_type(std::forward<U1>(key))) && noexcept(value_type(std::forward<U2>(value))))
			: key_(std::forward<U1>(key))
			, value_(std::forward<U2>(value)) {}
	public:
		key_type key_ = {};
		value_type value_ = {};

	};

private:
	class node_connect
	{
	public:
		node_connect* parent_;
		node_connect* left_child_;
		node_connect* right_child_;
		enum class color : char { red, black } color_ = color::red;
		bool is_nil_ = false;
	};

	class node : public node_connect
	{
	public:
		node(const pair& pair)
			: data_(pair) {}
		node(pair&& pair)
			: data_(std::move(pair)) {}

	public:
		pair data_ = {};

	};

public:
	class iterator
	{
		friend class red_black_tree;
	public:
		iterator() = default;
		iterator(node_connect* node)
			: node_(node) {}

	private:
		node_connect* node_;

	public:
		iterator& operator++()
		{
			assert(!node_->is_nil_);

			if (!node_->right_child_->is_nil_)
			{
				node_ = node_->right_child_;

				while (!node_->left_child_->is_nil_)
				{
					node_ = node_->left_child_;
				}
			}
			else
			{
				while (!node_->parent_->is_nil_ && node_->parent_->right_child_ == node_)
				{
					node_ = node_->parent_;
				}

				node_ = node_->parent_;
			}

			return *this;
		}
	};

public:
	red_black_tree(compare_type&& comp = compare_type{})
		: header_({ &header_, &header_, &header_, node_connect::color::black, true })
		, comp_(std::forward<compare_type>(comp)) {}
	~red_black_tree()
	{
		// 노드 정리 코드
		clear();
	}

	red_black_tree(const red_black_tree& _Other) = delete;
	red_black_tree(red_black_tree&& _Other) noexcept = delete;

public:
	red_black_tree& operator= (const red_black_tree& _Other) = delete;
	red_black_tree& operator= (red_black_tree&& _Other) noexcept = delete;

private:
	node_connect header_;
	compare_type comp_;

public:
	iterator insert(const pair& data)
	{
		node_connect* search_iter = header_.parent_;
		node_connect* searce_parent_node = &header_;
		bool is_left = false;

		// end일 때 까지 -> 이미 있는 값인지 검사 + 들어갈 위치 검색
		while (search_iter != &header_)
		{
			searce_parent_node = search_iter;

			if (comp_(data.key_, static_cast<node*>(search_iter)->data_.key_))
			{
				is_left = true;
				search_iter = search_iter->left_child_;
			}
			else if (comp_(static_cast<node*>(search_iter)->data_.key_, data.key_))
			{
				is_left = false;
				search_iter = search_iter->right_child_;
			}
			else
			{
				return search_iter;
			}
		}

		node_connect* new_node = new node(data);
		new_node->left_child_ = &header_;
		new_node->right_child_ = &header_;
		new_node->parent_ = searce_parent_node;

		if (searce_parent_node == &header_) // parent가 header -> 위치가 root (비어 있었음)
		{
			header_.parent_ = new_node;
			header_.left_child_ = new_node;
			header_.right_child_ = new_node;
		}
		else if (is_left) // 왼쪽으로 내려왔음
		{
			searce_parent_node->left_child_ = new_node;

			if (searce_parent_node == header_.left_child_) // 현재 위치의 부모 노드가 최소값 (+왼쪽으로 내려옴) -> 현재 값이 최소 값
			{
				header_.left_child_ = new_node;
			}
		}
		else // 오른쪽으로 내려왔음
		{
			searce_parent_node->right_child_ = new_node;

			if (searce_parent_node == header_.right_child_) // 현재 위치의 부모 노드가 최대값 (+오른쪽으로 내려옴) -> 현재 값이 최대 값
			{
				header_.right_child_ = new_node;
			}
		}

		// red-black 밸런싱
		// 새 node는 red.
		// 상향식 밸런스
		node_connect* target_node = new_node;

		while (true)
		{
			node_connect* parent_node = target_node->parent_;
			
			// 부모가 black이면 문제 없음
			if (parent_node->color_ == node_connect::color::black)
			{
				// target이 root면 black으로 만든다
				if (target_node == &header_)
				{
					target_node->color_ = node_connect::color::black;
				}

				return new_node;
			}
			// 이하 target_node의 parent_node는 모두 red인 경우,
			// 논리적으로 grandparent_node는 모두 black임

			node_connect* grandparent_node = parent_node->parent_;
			bool is_left_parent = grandparent_node->left_child_ == parent_node;
			node_connect* uncle_node = is_left_parent ? grandparent_node->right_child_ : grandparent_node->left_child_;

			// uncle_node가 red일 때
			if (uncle_node->color_ == node_connect::color::red)
			{
				// grandparent_node의 black을 아래로 전파후 grandparent_node는 red.
				// grandparent_node를 target으로 잡고 다시 진행.
				grandparent_node->color_ = node_connect::color::red;
				parent_node->color_ = node_connect::color::black;
				uncle_node->color_ = node_connect::color::black;
				target_node = grandparent_node;
				continue;
			}
			// 이하 uncle_node는 black.

			bool is_left_child = parent_node->left_child_ == target_node;

			// parent가 왼쪽, 오른쪽이냐에 따라 회전 방향이 달라짐
			// target이 오른쪽 자식(inner) (red)
			if ((is_left_parent && !is_left_child) || (!is_left_parent && is_left_child))
			{
				std::swap(target_node, parent_node);

				// target이 왼쪽 자식인 상황으로 맞추려는 작업.
				// parent_node에서 좌회전 후 노드 포인터 갱신.
				// parent는 target의 위치가 바뀐다.
				// brother_node도 기존 parent의 자식에서 기존 target의 자식으로 바뀐다.
				if (is_left_parent)
				{
					left_rotate(target_node);
				}
				else
				{
					right_rotate(target_node);
				}
			}

			// target은 왼쪽 자식(outer)임이 확정
			parent_node->color_ = node_connect::color::black;
			grandparent_node->color_ = node_connect::color::red;
			if (is_left_parent)
			{
				right_rotate(grandparent_node);
			}
			else
			{
				left_rotate(grandparent_node);
			}
		}
	}

	iterator find(key_type _Key) const
	{
		node_connect* search_iter = header_.parent_;

		while (search_iter != &header_)
		{
			if (comp_(_Key, static_cast<node*>(search_iter)->data_.key_))
			{
				search_iter = search_iter->left_child_;
			}
			else if (comp_(static_cast<node*>(search_iter)->data_.key_, _Key))
			{
				search_iter = search_iter->right_child_;
			}
			else
			{
				break;
			}
		}

		return search_iter;
	}

	iterator erase(iterator where)
	{
		assert(where.node_ != &header_);

		iterator return_iter = where;
		++return_iter;
		node_connect* target_node = where.node_;

		// 자식이 둘
		if (target_node->left_child_ != &header_ && target_node->right_child_ != &header_)
		{
			// 실제 지울 노드 -> 다음 노드
			// 현재 노드와 다음 노드의 연결 포인터를 전부 바꿔준다
			node_connect* next_node = return_iter.node_;

			node_connect* target_parent = target_node->parent_;
			node_connect* target_left = target_node->left_child_;
			node_connect* target_right = target_node->right_child_;
			node_connect* next_parent = next_node->parent_;
			node_connect* next_left = next_node->left_child_;
			node_connect* next_right = next_node->right_child_;

			// 논리상 next_left는 nil이어야 함
			assert(next_left == &header_);

			if (target_parent == &header_)
			{
				header_.parent_ = next_node;
			}
			else if (target_parent->left_child_ == target_node)
			{
				target_parent->left_child_ = next_node;
			}
			else
			{
				target_parent->right_child_ = next_node;
			}
			next_node->parent_ = target_parent;

			target_left->parent_ = next_node;
			next_node->left_child_ = target_left;

			target_node->left_child_ = &header_;

			if (next_right != &header_)
			{
				next_right->parent_ = target_node;
			}
			target_node->right_child_ = next_right;

			if (target_right != next_node) // target, next가 떨어진 경우
			{
				target_right->parent_ = next_node;
				next_node->right_child_ = target_right;

				next_parent->left_child_ = target_node; // next는 target_right != next_node일 때 항상 왼쪽 자식임
				target_node->parent_ = next_parent;
			}
			else // target, next가 바로 붙어 있는 경우
			{
				target_node->parent_ = next_node;
				next_node->right_child_ = target_node;
			}

			std::swap(target_node->color_, next_node->color_); // 색상도 바꿔야 함.
		}

		// 이하 자식이 하나
		// 둘인 경우 위에서 처리 했는데, 이후 자식은 논리적으로 1개이거나 0개여야 함
		node_connect* parent = target_node->parent_;
		node_connect* child = target_node->left_child_ != &header_ ? target_node->left_child_ : target_node->right_child_;

		if (header_.left_child_ == target_node)
		{
			header_.left_child_ = child != &header_ ? child : parent;
		}
		if (header_.right_child_ == target_node)
		{
			header_.right_child_ = child != &header_ ? child : parent;
		}

		if (child != &header_)
		{
			child->parent_ = parent;
		}

		if (parent == &header_)
		{
			header_.parent_ = child;
		}
		else if (parent->left_child_ == target_node)
		{
			parent->left_child_ = child;
		}
		else
		{
			parent->right_child_ = child;
		}

		node_connect::color target_color = target_node->color_;
		delete static_cast<node*>(target_node);

		// red-black 밸런싱
		// 지워진 노드의 색상이 red라면 red-black 규칙 위반 아님
		if (target_color == node_connect::color::red)
		{
			return return_iter;
		}


		
	}

	void left_rotate(node_connect* where)
	{
		node_connect* parent = where->parent_;
		node_connect* right = where->right_child_;
		assert(right != &header_);
		node_connect* right_left = right->left_child_;

		// 포인터 갱신이 필요한건 총 4개
		// parent, where, right, right_left
		// 여기서 parent는 header일 수 있고(이 경우 where는 root)
		// right_left는 header일 수 있음
		// header의 포인터 값은 변경하면 안됨
		// 
		// right와 parent 연결
		// parent가 nil일 수 있음. == where가 root였다
		// ㄴ parent의 자식을 갱신하지 않고, header의 parent(root)를 right로 갱신해야 함
		// where와 right 연결
		// where와 right_left 연결
		// right_left가 nil일 수 있음
		// ㄴ right_left의 parent를 갱신하지 않아야 함

		if (parent == &header_)
		{
			header_.parent_ = right;
		}
		else
		{
			if (where == parent->left_child_)
			{
				parent->left_child_ = right;
			}
			else
			{
				parent->right_child_ = right;
			}
		}
		right->parent_ = parent;

		where->parent_ = right;
		right->left_child_ = where;

		if (right_left != &header_)
		{
			right_left->parent_ = where;
		}
		where->right_child_ = right_left;
	}

	void right_rotate(node_connect* where)
	{
		node_connect* parent = where->parent_;
		node_connect* left = where->left_child_;
		assert(left != &header_);
		node_connect* left_right = left->right_child_;

		// 반대로(대칭)
		// left, right를 전부 바꿔주면 될 듯

		if (parent == &header_)
		{
			header_.parent_ = left;
		}
		else
		{
			if (where == parent->right_child_)
			{
				parent->right_child_ = left;
			}
			else
			{
				parent->left_child_ = left;
			}
		}
		left->parent_ = parent;

		where->parent_ = left;
		left->right_child_ = where;

		if (left_right != &header_)
		{
			left_right->parent_ = where;
		}
		where->left_child_ = left_right;
	}

	void clear()
	{
		clear(header_.parent_);

		header_.parent_ = &header_;
		header_.left_child_ = &header_;
		header_.right_child_ = &header_;
	}

	void clear(node_connect* ptr)
	{
		if (ptr == &header_)
		{
			return;
		}

		clear(ptr->left_child_);
		clear(ptr->right_child_);
		delete static_cast<node*>(ptr);
	}

	iterator begin()
	{
		return header_.left_child_;
	}
	iterator End()
	{
		return &header_;
	}

};
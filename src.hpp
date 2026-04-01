#ifndef SJTU_LIST_HPP
#define SJTU_LIST_HPP

#include <cstddef>
#include <utility>
#include <new>

namespace sjtu {

template <typename T> class list {
  struct node_base {
    node_base *prev;
    node_base *next;
    bool is_sentinel;
    explicit node_base(bool sent) : prev(this), next(this), is_sentinel(sent) {}
  };
  struct node : node_base {
    alignas(T) unsigned char storage[sizeof(T)];
    T *value_ptr() { return reinterpret_cast<T *>(&storage); }
    const T *value_ptr() const { return reinterpret_cast<const T *>(&storage); }
    explicit node(const T &v) : node_base(false) { new (value_ptr()) T(v); }
    ~node() { value_ptr()->~T(); }
  };

  node_base *sent;
  size_t sz;

  static node *as_node(node_base *p) { return static_cast<node *>(p); }
  static const node *as_node(const node_base *p) { return static_cast<const node *>(p); }

  void link_before(node_base *pos, node_base *cur) {
    cur->next = pos;
    cur->prev = pos->prev;
    pos->prev->next = cur;
    pos->prev = cur;
  }
  void unlink(node_base *cur) {
    cur->prev->next = cur->next;
    cur->next->prev = cur->prev;
    cur->next = cur->prev = cur;
  }

public:
  class const_iterator;
  class iterator {
    friend class list;
    friend class const_iterator;
    node_base *cur;
    node_base *sent;

    iterator(node_base *c, node_base *s) : cur(c), sent(s) {}
  public:
    iterator() : cur(nullptr), sent(nullptr) {}

    iterator &operator++() { cur = cur->next; return *this; }
    iterator &operator--() { cur = cur->prev; return *this; }
    iterator operator++(int) { iterator tmp(*this); ++(*this); return tmp; }
    iterator operator--(int) { iterator tmp(*this); --(*this); return tmp; }

    T &operator*() const noexcept { return *as_node(cur)->value_ptr(); }
    T *operator->() const noexcept { return as_node(cur)->value_ptr(); }

    friend bool operator==(const iterator &a, const iterator &b) { return a.cur == b.cur; }
    friend bool operator!=(const iterator &a, const iterator &b) { return !(a == b); }
  };

  class const_iterator {
    friend class list;
    node_base *cur;
    node_base *sent;
    const_iterator(node_base *c, node_base *s) : cur(c), sent(s) {}
  public:
    const_iterator() : cur(nullptr), sent(nullptr) {}
    const_iterator(const iterator &it) : cur(it.cur), sent(it.sent) {}

    const_iterator &operator++() { cur = cur->next; return *this; }
    const_iterator &operator--() { cur = cur->prev; return *this; }
    const_iterator operator++(int) { const_iterator tmp(*this); ++(*this); return tmp; }
    const_iterator operator--(int) { const_iterator tmp(*this); --(*this); return tmp; }

    const T &operator*() const noexcept { return *as_node(cur)->value_ptr(); }
    const T *operator->() const noexcept { return as_node(cur)->value_ptr(); }

    friend bool operator==(const const_iterator &a, const const_iterator &b) { return a.cur == b.cur; }
    friend bool operator!=(const const_iterator &a, const const_iterator &b) { return !(a == b); }
    friend bool operator==(const const_iterator &a, const iterator &b) { return a.cur == b.cur; }
    friend bool operator==(const iterator &a, const const_iterator &b) { return a.cur == b.cur; }
    friend bool operator!=(const const_iterator &a, const iterator &b) { return !(a == b); }
    friend bool operator!=(const iterator &a, const const_iterator &b) { return !(a == b); }
  };

  list() : sent(new node_base(true)), sz(0) {}

  list(const list &other) : list() {
    for (auto it = other.cbegin(); it != other.cend(); ++it) push_back(*it);
  }

  list &operator=(const list &other) {
    if (this == &other) return *this;
    list tmp(other);
    swap(tmp);
    return *this;
  }

  ~list() { clear(); delete sent; }

  void swap(list &other) noexcept {
    std::swap(sent, other.sent);
    std::swap(sz, other.sz);
  }

  T &front() noexcept { return *as_node(sent->next)->value_ptr(); }
  T &back() noexcept { return *as_node(sent->prev)->value_ptr(); }
  const T &front() const noexcept { return *as_node(sent->next)->value_ptr(); }
  const T &back() const noexcept { return *as_node(sent->prev)->value_ptr(); }

  iterator begin() noexcept { return iterator(sent->next, sent); }
  const_iterator begin() const noexcept { return const_iterator(sent->next, sent); }
  const_iterator cbegin() const noexcept { return const_iterator(sent->next, sent); }

  iterator end() noexcept { return iterator(sent, sent); }
  const_iterator end() const noexcept { return const_iterator(sent, sent); }
  const_iterator cend() const noexcept { return const_iterator(sent, sent); }

  bool empty() const noexcept { return sz == 0; }
  size_t size() const noexcept { return sz; }

  void clear() noexcept {
    node_base *cur = sent->next;
    while (cur != sent) {
      node_base *nxt = cur->next;
      delete as_node(cur);
      cur = nxt;
    }
    sent->next = sent->prev = sent;
    sz = 0;
  }

  iterator insert(iterator pos, const T &value) {
    if (pos.sent != sent) return end();
    node *n = new node(value);
    link_before(pos.cur, n);
    ++sz;
    return iterator(n, sent);
  }

  iterator erase(iterator pos) noexcept {
    if (pos.sent != sent || pos.cur == sent) return end();
    node_base *nxt = pos.cur->next;
    unlink(pos.cur);
    delete as_node(pos.cur);
    --sz;
    return iterator(nxt, sent);
  }

  void push_front(const T &value) { insert(begin(), value); }
  void push_back(const T &value) { insert(end(), value); }

  void pop_front() noexcept { erase(begin()); }
  void pop_back() noexcept { iterator it(sent->prev, sent); erase(it); }
};

} // namespace sjtu

#endif // SJTU_LIST_HPP

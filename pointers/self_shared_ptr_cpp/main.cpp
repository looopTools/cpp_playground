#include <atomic>
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <iostream>

template<typename T>
struct ctrl_blk {
  std::atomic<size_t> _reference_count{0};
  T* _ptr{nullptr};
};

template<typename T>
class my_shared_ptr {
public:
  my_shared_ptr(){}

  my_shared_ptr(const T& value) {
    _ctrl = new ctrl_blk<T>{};
    _ctrl->_ptr = new T(value);
    _ctrl->_reference_count = 1;
  }

  my_shared_ptr(T* ptr) {
    _ctrl = new ctrl_blk<T>{};
    _ctrl->_ptr = ptr;

    _ctrl->_reference_count = 1;
  }

  my_shared_ptr(const my_shared_ptr<T>& other) {
    _ctrl = other._ctrl;
    if (_ctrl) {
        _ctrl->_reference_count += 1;
    }
  }

  my_shared_ptr(my_shared_ptr<T>&& other) {
    _ctrl = other._ctrl;
    other._ctrl = nullptr;
  }

  ~my_shared_ptr() {
      release();
  }

  T* get() {
    return _ctrl == nullptr ? nullptr : _ctrl->_ptr;
  }

  size_t ref_cnt() {
    return _ctrl == nullptr ? 0u : _ctrl->_reference_count.load();
  }

  // Operators
public:
    my_shared_ptr<T>& operator=(const my_shared_ptr<T>& other) {

    if (this == &other) {
      return *this;
    }
    release();

    _ctrl = other._ctrl;
    if (_ctrl) {
        _ctrl->_reference_count += 1;
    }
    return *this;
  }

  my_shared_ptr<T>& operator=(my_shared_ptr<T>&& other) {

    if (this == &other) {
      return *this;
    }
    release();
    _ctrl = other._ctrl;
    other._ctrl = nullptr;
    return *this;
  }

private:

  void release() {
    if (_ctrl && --_ctrl->_reference_count == 0) {
      delete _ctrl->_ptr;
      delete _ctrl;
    }

    _ctrl = nullptr;
  }

private:
  ctrl_blk<T>* _ctrl{};
};


template<typename T> my_shared_ptr<T> make_my_shared(T value) {

  T* tmp = new T{};
  *tmp = value;
  my_shared_ptr<T> ptr{tmp};
  return ptr;

}


int main(void)
{
  my_shared_ptr<int> ptr{};
  assert(ptr.get() == nullptr);
  ptr = make_my_shared(10);
  assert(ptr.get() != nullptr);
  assert(*(ptr.get()) == 10);
  assert(ptr.ref_cnt() == 1);

  my_shared_ptr<int> ptr2{ptr};
  assert(ptr.ref_cnt() == 2);
  my_shared_ptr<int> ptr3 = std::move(ptr2);
  assert(ptr.ref_cnt() == 2);
  assert(ptr2.get() == nullptr);
}

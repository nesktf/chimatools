#ifndef CHIMATOOLS_HPP
#define CHIMATOOLS_HPP

#include <chimatools/chimatools.h>

#include <stdexcept>
#include <string_view>
#include <utility>

#ifndef CHIMA_ASSERT
#include <cassert>
#define CHIMA_ASSERT assert
#endif

#ifdef CHIMA_INCLUDE_IOSTREAM
#include <iostream>
#endif

namespace chima {

using Status = chima_Status;
using Alloc = chima_Alloc;
using Color4 = chima_Color4;
using StreamFunc = chima_StreamFunc;
using ImageDepth = chima_ImageDepth;
using ImageFlags = chima_ImageFlags;
using ImageFormat = chima_ImageFormat;
using SheetFlags = chima_SheetFlags;
using PackMethod = chima_PackMethod;
using Sprite = chima_Sprite;
using AnimEntry = chima_AnimEntry;
using SpritesheetOpts = chima_SpritesheetOpts;

using std::in_place_t;
constexpr inline in_place_t in_place;

struct unexpect_t {};

constexpr inline unexpect_t unexpect;

template<typename T>
class ArrayView {
public:
  using value_type = T;
  using size_type = size_t;
  using difference_type = ptrdiff_t;
  using pointer = T*;
  using const_pointer = const T*;
  using reference = T&;
  using const_reference = const T&;
  using iterator = T*;
  using const_iterator = const T*;

  ArrayView() noexcept : _data(nullptr), _size(0) {}

  ArrayView(T* data, size_t size) noexcept :
      _data(data && size ? data : nullptr), _size(data && size ? size : 0) {}

public:
  bool empty() const noexcept { return _size == 0; }

  T* data() const noexcept { return _data; }

  size_t size() const noexcept { return _size; }

  T& operator[](size_t index) const noexcept {
    CHIMA_ASSERT(index < _size && "Index out of range in ArrayView");
    return _data[index];
  }

  T& at(size_t index) const {
#ifdef __cpp_exceptions
    if (index >= _size) {
      throw std::out_of_range("ArrayView::at index out of range");
    }
#else
    CHIMA_ASSERT(index < _size && "Index out of range in ArrayView");
#endif
    return _data[index];
  }

  T& front() const noexcept {
    CHIMA_ASSERT(_size > 0 && "ArrayView::front called on empty view");
    return _data[0];
  }

  T& back() const noexcept {
    CHIMA_ASSERT(_size > 0 && "ArrayView::back called on empty view");
    return _data[_size - 1];
  }

  T* begin() const noexcept { return _data; }

  T* end() const noexcept { return _data + _size; }

  const T* cbegin() const noexcept { return _data; }

  const T* cend() const noexcept { return _data + _size; }

private:
  T* _data;
  size_t _size;
};

class Error final : public std::exception {
public:
  Error() noexcept : _status(CHIMA_OK) {}

  explicit Error(Status status) noexcept : _status(status) {}

public:
  const char* what() const noexcept override {
    switch (_status) {
      case CHIMA_OK:
        return "OK";
      case CHIMA_ERROR_INVALID_ARGUMENT:
        return "Invalid argument";
      case CHIMA_ERROR_OUT_OF_MEMORY:
        return "Out of memory";
      case CHIMA_ERROR_IO:
        return "I/O error";
      case CHIMA_ERROR_INVALID_SIGNATURE:
        return "Invalid signature";
      case CHIMA_ERROR_UNSUPPORTED:
        return "Unsupported format";
      case CHIMA_ERROR_CORRUPT_DATA:
        return "Corrupt data";
      default:
        return "Unknown error";
    }
  }

  Status code() const noexcept { return _status; }

private:
  Status _status;
};

template<typename T>
class Expected final {
private:
  static_assert(!std::is_reference_v<T> && !std::is_void_v<T>, "T must be an object type");
  static_assert(!std::is_const_v<T> && !std::is_volatile_v<T>, "T must not be CV qualified");

public:
  template<typename = std::enable_if_t<std::is_default_constructible_v<T>>>
  Expected() noexcept(std::is_nothrow_default_constructible_v<T>) : _obj(), _status(CHIMA_OK) {}

  template<typename... Args>
  Expected(in_place_t, Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) :
      _obj(std::forward<Args>(args)...), _status(CHIMA_OK) {}

  Expected(const T& obj) noexcept(std::is_nothrow_copy_constructible_v<T>) :
      _obj(obj), _status(CHIMA_OK) {}

  Expected(T&& obj) noexcept(std::is_nothrow_move_constructible_v<T>) :
      _obj(std::move(obj)), _status(CHIMA_OK) {}

  Expected(unexpect_t, Status status) : _dummy(), _status(status) {
    CHIMA_ASSERT(_status != CHIMA_OK);
  }

  Expected(const Error& err) : _dummy(), _status(err.code()) { CHIMA_ASSERT(_status != CHIMA_OK); }

  Expected(Expected&& other) noexcept(std::is_nothrow_move_constructible_v<T>) :
      _status(other.code()) {
    if (other.has_value()) {
      new (&_obj) T(std::move(*other));
    }
  }

  Expected(const Expected& other) noexcept(std::is_nothrow_copy_constructible_v<T>) :
      _status(other.code()) {
    if (other.has_value()) {
      new (&_obj) T(*other);
    }
  }

  ~Expected() noexcept {
    if (has_value()) {
      _obj.~T();
    }
  }

  Expected& operator=(const Expected& other) noexcept(std::is_nothrow_copy_constructible_v<T> &&
                                                      std::is_nothrow_copy_assignable_v<T>) {
    if (this == &other) {
      return *this;
    }
    if (has_value() && other.has_value()) {
      _obj = other._obj;
    } else if (has_value() && !other.has_value()) {
      _obj.~T();
      _status = other._status;
    } else if (!has_value() && other.has_value()) {
      new (&_obj) T(other._obj);
      _status = CHIMA_OK;
    } else {
      _status = other._status;
    }
    return *this;
  }

  Expected& operator=(Expected&& other) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                 std::is_nothrow_move_assignable_v<T>) {
    if (this == &other) {
      return *this;
    }
    if (has_value() && other.has_value()) {
      _obj = std::move(other._obj);
    } else if (has_value() && !other.has_value()) {
      _obj.~T();
      _status = other._status;
    } else if (!has_value() && other.has_value()) {
      new (&_obj) T(std::move(other._obj));
      _status = CHIMA_OK;
    } else {
      _status = other._status;
    }
    return *this;
  }

  Expected& operator=(const T& obj) noexcept(std::is_nothrow_copy_constructible_v<T> &&
                                             std::is_nothrow_copy_assignable_v<T>) {
    if (has_value()) {
      _obj = obj;
    } else {
      new (&_obj) T(obj);
      _status = CHIMA_OK;
    }
    return *this;
  }

  Expected& operator=(T&& obj) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                        std::is_nothrow_move_assignable_v<T>) {
    if (has_value()) {
      _obj = std::move(obj);
    } else {
      new (&_obj) T(std::move(obj));
      _status = CHIMA_OK;
    }
    return *this;
  }

  Expected& operator=(const Error& err) noexcept {
    if (has_value()) {
      _obj.~T();
    }
    _status = err.code();
    CHIMA_ASSERT(_status != CHIMA_OK);
    return *this;
  }

public:
  Status code() const noexcept { return _status; }

  bool has_value() const noexcept { return _status == CHIMA_OK; }

  bool has_error() const noexcept { return !has_value(); }

  explicit operator bool() const noexcept { return has_value(); }

  Error error() const noexcept { return Error(_status); }

public:
  T& operator*() & noexcept {
    CHIMA_ASSERT(has_value() && "Valueless Expected");
    return _obj;
  }

  const T& operator*() const& noexcept {
    CHIMA_ASSERT(has_value() && "Valueless Expected");
    return _obj;
  }

  T&& operator*() && noexcept {
    CHIMA_ASSERT(has_value() && "Valueless Expected");
    return std::move(_obj);
  }

  const T&& operator*() const&& noexcept {
    CHIMA_ASSERT(has_value() && "Valueless Expected");
    return std::move(_obj);
  }

  T* operator->() noexcept {
    CHIMA_ASSERT(has_value() && "Valueless Expected");
    return &_obj;
  }

  const T* operator->() const noexcept {
    CHIMA_ASSERT(has_value() && "Valueless Expected");
    return &_obj;
  }

  T& value() & {
#ifdef __cpp_exceptions
    if (!has_value()) {
      throw Error(_status);
    }
#else
    CHIMA_ASSERT(has_value() && "Valueless Expected");
#endif
    return _obj;
  }

  const T& value() const& {
#ifdef __cpp_exceptions
    if (!has_value()) {
      throw Error(_status);
    }
#else
    CHIMA_ASSERT(has_value() && "Valueless Expected");
#endif
    return _obj;
  }

  T&& value() && {
#ifdef __cpp_exceptions
    if (!has_value()) {
      throw Error(_status);
    }
#else
    CHIMA_ASSERT(has_value() && "Valueless Expected");
#endif
    return std::move(_obj);
  }

  const T&& value() const&& {
#ifdef __cpp_exceptions
    if (!has_value()) {
      throw Error(_status);
    }
#else
    CHIMA_ASSERT(has_value() && "Valueless Expected");
#endif
    return std::move(_obj);
  }

  template<typename U>
  T value_or(U&& def) const& {
    return has_value() ? **this : static_cast<T>(std::forward<U>(def));
  }

  template<typename U>
  T value_or(U&& def) && {
    return has_value() ? std::move(**this) : static_cast<T>(std::forward<U>(def));
  }

public:
  template<typename F>
  auto and_then(F&& f) & -> decltype(std::forward<F>(f)(std::declval<T&>())) {
    using Ret = decltype(std::forward<F>(f)(std::declval<T&>()));
    if (has_value()) {
      return std::forward<F>(f)(**this);
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto and_then(F&& f) && -> decltype(std::forward<F>(f)(std::declval<T&&>())) {
    using Ret = decltype(std::forward<F>(f)(std::declval<T&&>()));
    if (has_value()) {
      return std::forward<F>(f)(std::move(**this));
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto and_then(F&& f) const& -> decltype(std::forward<F>(f)(std::declval<const T&>())) {
    using Ret = decltype(std::forward<F>(f)(std::declval<const T&>()));
    if (has_value()) {
      return std::forward<F>(f)(**this);
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto and_then(F&& f) const&& -> decltype(std::forward<F>(f)(std::declval<const T&&>())) {
    using Ret = decltype(std::forward<F>(f)(std::declval<const T&&>()));
    if (has_value()) {
      return std::forward<F>(f)(std::move(**this));
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto transform(
    F&& f) & -> Expected<std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<T&>()))>> {
    using RetVal = std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<T&>()))>;
    using Ret = Expected<RetVal>;
    if (has_value()) {
      return Ret(in_place, std::forward<F>(f)(**this));
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto transform(
    F&& f) && -> Expected<std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<T&&>()))>> {
    using RetVal = std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<T&&>()))>;
    using Ret = Expected<RetVal>;
    if (has_value()) {
      return Ret(in_place, std::forward<F>(f)(std::move(**this)));
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto transform(F&& f)
    const& -> Expected<std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<const T&>()))>> {
    using RetVal = std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<const T&>()))>;
    using Ret = Expected<RetVal>;
    if (has_value()) {
      return Ret(in_place, std::forward<F>(f)(**this));
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto transform(F&& f) const&& -> Expected<
    std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<const T&&>()))>> {
    using RetVal = std::remove_cv_t<decltype(std::forward<F>(f)(std::declval<const T&&>()))>;
    using Ret = Expected<RetVal>;
    if (has_value()) {
      return Ret(in_place, std::forward<F>(f)(std::move(**this)));
    } else {
      return Ret(unexpect, _status);
    }
  }

  template<typename F>
  auto or_else(F&& f) & {
    using Ret = decltype(_invoke_error_fn(std::forward<F>(f), _status));
    if constexpr (std::is_void_v<Ret>) {
      if (!has_value()) {
        _invoke_error_fn(std::forward<F>(f), _status);
      }
      return *this;
    } else if constexpr (std::is_same_v<std::decay_t<Ret>, Expected<T>>) {
      if (has_value()) {
        return *this;
      } else {
        return _invoke_error_fn(std::forward<F>(f), _status);
      }
    } else {
      if (has_value()) {
        return Expected<T>(in_place, **this);
      } else {
        return Expected<T>(in_place, _invoke_error_fn(std::forward<F>(f), _status));
      }
    }
  }

  template<typename F>
  auto or_else(F&& f) && {
    using Ret = decltype(_invoke_error_fn(std::forward<F>(f), _status));
    if constexpr (std::is_void_v<Ret>) {
      if (!has_value()) {
        _invoke_error_fn(std::forward<F>(f), _status);
      }
      return std::move(*this);
    } else if constexpr (std::is_same_v<std::decay_t<Ret>, Expected<T>>) {
      if (has_value()) {
        return std::move(*this);
      } else {
        return _invoke_error_fn(std::forward<F>(f), _status);
      }
    } else {
      if (has_value()) {
        return Expected<T>(in_place, std::move(**this));
      } else {
        return Expected<T>(in_place, _invoke_error_fn(std::forward<F>(f), _status));
      }
    }
  }

  template<typename F>
  auto or_else(F&& f) const& {
    using Ret = decltype(_invoke_error_fn(std::forward<F>(f), _status));
    if constexpr (std::is_void_v<Ret>) {
      if (!has_value()) {
        _invoke_error_fn(std::forward<F>(f), _status);
      }
      return *this;
    } else if constexpr (std::is_same_v<std::decay_t<Ret>, Expected<T>>) {
      if (has_value()) {
        return *this;
      } else {
        return _invoke_error_fn(std::forward<F>(f), _status);
      }
    } else {
      if (has_value()) {
        return Expected<T>(in_place, **this);
      } else {
        return Expected<T>(in_place, _invoke_error_fn(std::forward<F>(f), _status));
      }
    }
  }

  template<typename F>
  auto or_else(F&& f) const&& {
    using Ret = decltype(_invoke_error_fn(std::forward<F>(f), _status));
    if constexpr (std::is_void_v<Ret>) {
      if (!has_value()) {
        _invoke_error_fn(std::forward<F>(f), _status);
      }
      return std::move(*this);
    } else if constexpr (std::is_same_v<std::decay_t<Ret>, Expected<T>>) {
      if (has_value()) {
        return std::move(*this);
      } else {
        return _invoke_error_fn(std::forward<F>(f), _status);
      }
    } else {
      if (has_value()) {
        return Expected<T>(in_place, std::move(**this));
      } else {
        return Expected<T>(in_place, _invoke_error_fn(std::forward<F>(f), _status));
      }
    }
  }

private:
  template<typename F>
  static decltype(auto) _invoke_error_fn(F&& f, Status status) {
    if constexpr (std::is_invocable_v<F, Status>) {
      return std::forward<F>(f)(status);
    } else if constexpr (std::is_invocable_v<F, Error>) {
      return std::forward<F>(f)(Error(status));
    } else if constexpr (std::is_invocable_v<F, const Error&>) {
      const Error err(status);
      return std::forward<F>(f)(err);
    } else {
      return std::forward<F>(f)();
    }
  }

private:
  union {
    char _dummy;
    T _obj;
  };

  Status _status;
};

namespace detail {

#ifdef CHIMA_INCLUDE_IOSTREAM
inline StreamFunc make_istream_wrapper() {
  StreamFunc func;
  func.read = +[](void* buff, size_t sz, size_t nmemb, void* src) noexcept -> size_t {
    auto& str = *static_cast<std::istream*>(src);
    try {
      if (sz == 0 || nmemb == 0) {
        return 0;
      }
      str.read(static_cast<char*>(buff), static_cast<std::streamsize>(sz * nmemb));
      return static_cast<size_t>(str.gcount() / sz);
    } catch (...) {
      return 0;
    }
  };
  func.seek = +[](void* src, long offset, int origin) noexcept -> int {
    auto& str = *static_cast<std::istream*>(src);
    try {
      std::ios_base::seekdir dir;
      switch (origin) {
        case CHIMA_SEEK_SET:
          dir = std::ios_base::beg;
          break;
        case CHIMA_SEEK_CUR:
          dir = std::ios_base::cur;
          break;
        case CHIMA_SEEK_END:
          dir = std::ios_base::end;
          break;
        default:
          return -1;
      }
      str.clear();
      str.seekg(offset, dir);
      return str.fail() ? -1 : 0;
    } catch (...) {
      return -1;
    }
  };
  func.tell = +[](void* src) noexcept -> long {
    auto& str = *static_cast<std::istream*>(src);
    try {
      return static_cast<long>(str.tellg());
    } catch (...) {
      return -1;
    }
  };
  func.eof = +[](void* src) noexcept -> int {
    auto& str = *static_cast<std::istream*>(src);
    try {
      return str.eof() ? 1 : 0;
    } catch (...) {
      return 1;
    }
  };
  return func;
}
#endif

} // namespace detail

class Image {
public:
  static Expected<Image> make_blank(uint32_t width, uint32_t height, ImageDepth depth,
                                    const Color4* color = nullptr) noexcept {
    auto image = chima_blank_image(width, height, depth, color);
    if (auto res = CHIMA_CHECK(image); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, image};
  }

  static Expected<Image> load(std::string_view path, ImageDepth depth,
                              uint32_t flags = 0) noexcept {
    auto image = chima_load_image_filen(path.data(), path.size(), depth, flags);
    if (auto res = CHIMA_CHECK(image); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, image};
  }

  static Expected<Image> load(const void* data, size_t size, ImageDepth depth,
                              uint32_t flags = 0) noexcept {
    auto image = chima_load_image_memory(data, size, depth, flags);
    if (auto res = CHIMA_CHECK(image); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, image};
  }

  static Expected<Image> load(const StreamFunc& func, void* src, ImageDepth depth,
                              uint32_t flags = 0) noexcept {
    auto image = chima_load_image_stream(&func, src, depth, flags);
    if (auto res = CHIMA_CHECK(image); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, image};
  }

#ifdef CHIMA_INCLUDE_IOSTREAM
  static Expected<Image> load(std::istream& str, ImageDepth depth, uint32_t flags = 0) {
    const auto funcs = detail::make_istream_wrapper();
    return load(funcs, &str, depth, flags);
  }
#endif

public:
  Image() noexcept : _image(nullptr) {}

  explicit Image(chima_Image image) noexcept : _image(image) {}

  explicit Image(uint32_t width, uint32_t height, ImageDepth depth,
                 const Color4* color = nullptr) :
      Image(make_blank(width, height, depth, color).value()) {}

  explicit Image(std::string_view path, ImageDepth depth, uint32_t flags = 0) :
      Image(load(path, depth, flags).value()) {}

  explicit Image(const void* data, size_t size, ImageDepth depth, uint32_t flags = 0) :
      Image(load(data, size, depth, flags).value()) {}

  explicit Image(const StreamFunc& func, void* src, ImageDepth depth, uint32_t flags = 0) :
      Image(load(func, src, depth, flags).value()) {}

#ifdef CHIMA_INCLUDE_IOSTREAM
  explicit Image(std::istream& str, ImageDepth depth, uint32_t flags = 0) :
      Image(load(str, depth, flags).value()) {}
#endif

public:
  ~Image() noexcept { chima_destroy_image(_image); }

  Image(const Image&) = delete;
  Image& operator=(const Image&) = delete;

  Image(Image&& other) noexcept : _image(std::exchange(other._image, nullptr)) {}

  Image& operator=(Image&& other) noexcept {
    if (&other != this) {
      chima_destroy_image(_image);
      _image = std::exchange(other._image, nullptr);
    }
    return *this;
  }

public:
  uint32_t width() const noexcept { return chima_image_width(_image); }

  uint32_t height() const noexcept { return chima_image_height(_image); }

  uint8_t channels() const noexcept { return chima_image_channels(_image); }

  ImageDepth depth() const noexcept { return chima_image_depth(_image); }

  void* data() const noexcept { return chima_image_data(_image); }

  uint8_t* data_u8() const noexcept {
    return depth() == CHIMA_DEPTH_8U ? static_cast<uint8_t*>(data()) : nullptr;
  }

  uint16_t* data_u16() const noexcept {
    return depth() == CHIMA_DEPTH_16U ? static_cast<uint16_t*>(data()) : nullptr;
  }

  float* data_f32() const noexcept {
    return depth() == CHIMA_DEPTH_32F ? static_cast<float*>(data()) : nullptr;
  }

  chima_Image handle() const noexcept { return _image; }

  chima_Image release() noexcept { return std::exchange(_image, nullptr); }

  explicit operator bool() const noexcept { return _image != nullptr; }

private:
  chima_Image _image;
};

class ImageAnim {
public:
  static Expected<ImageAnim> load(std::string_view path, ImageDepth depth = CHIMA_DEPTH_8U,
                                  uint32_t flags = 0) noexcept {
    auto anim = chima_load_anim_filen(path.data(), path.size(), depth, flags);
    if (auto res = CHIMA_CHECK(anim); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, anim};
  }

  static Expected<ImageAnim> load(const void* data, size_t size, ImageDepth depth,
                                  uint32_t flags = 0) noexcept {
    auto anim = chima_load_anim_memory(data, size, depth, flags);
    if (auto res = CHIMA_CHECK(anim); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, anim};
  }

  static Expected<ImageAnim> load(const StreamFunc& func, void* src,
                                  ImageDepth depth = CHIMA_DEPTH_8U, uint32_t flags = 0) noexcept {
    auto anim = chima_load_anim_stream(&func, src, depth, flags);
    if (auto res = CHIMA_CHECK(anim); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, anim};
  }

#ifdef CHIMA_INCLUDE_IOSTREAM
  static Expected<ImageAnim> load(std::istream& str, ImageDepth depth = CHIMA_DEPTH_8U,
                                  uint32_t flags = 0) {
    const auto funcs = detail::make_istream_wrapper();
    return load(funcs, &str, depth, flags);
  }
#endif

public:
  ImageAnim() noexcept : _anim(nullptr) {}

  explicit ImageAnim(chima_ImageAnim anim) noexcept : _anim(anim) {}

  explicit ImageAnim(std::string_view path, ImageDepth depth = CHIMA_DEPTH_8U,
                     uint32_t flags = 0) : ImageAnim(load(path, depth, flags).value()) {}

  explicit ImageAnim(const void* data, size_t size, ImageDepth depth, uint32_t flags = 0) :
      ImageAnim(load(data, size, depth, flags).value()) {}

  explicit ImageAnim(const StreamFunc& func, void* src, ImageDepth depth = CHIMA_DEPTH_8U,
                     uint32_t flags = 0) : ImageAnim(load(func, src, depth, flags).value()) {}

#ifdef CHIMA_INCLUDE_IOSTREAM
  explicit ImageAnim(std::istream& str, ImageDepth depth = CHIMA_DEPTH_8U, uint32_t flags = 0) :
      ImageAnim(load(str, depth, flags).value()) {}
#endif

public:
  ~ImageAnim() noexcept { chima_destroy_anim(_anim); }

  ImageAnim(const ImageAnim&) = delete;
  ImageAnim& operator=(const ImageAnim&) = delete;

  ImageAnim(ImageAnim&& other) noexcept : _anim(std::exchange(other._anim, nullptr)) {}

  ImageAnim& operator=(ImageAnim&& other) noexcept {
    if (&other != this) {
      chima_destroy_anim(_anim);
      _anim = std::exchange(other._anim, nullptr);
    }
    return *this;
  }

public:
  ArrayView<const AnimEntry> entries() const noexcept {
    if (!_anim) {
      return {};
    }
    const AnimEntry* ptr = nullptr;
    size_t count = 0;
    if (chima_anim_data(_anim, &ptr, &count) != CHIMA_OK || !ptr) {
      return {};
    }
    return {ptr, count};
  }

  chima_ImageAnim handle() const noexcept { return _anim; }

  chima_ImageAnim release() noexcept { return std::exchange(_anim, nullptr); }

  explicit operator bool() const noexcept { return _anim != nullptr; }

private:
  chima_ImageAnim _anim;
};

using Anim = ImageAnim;

class AtlasBuff {
public:
  static Expected<AtlasBuff> create() noexcept {
    auto atlas = chima_create_atlas_buff();
    if (auto res = CHIMA_CHECK(atlas); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, atlas};
  }

public:
  AtlasBuff() : AtlasBuff(create().value()) {}

  explicit AtlasBuff(chima_AtlasBuff atlas) noexcept : _atlas(atlas) {}

public:
  ~AtlasBuff() noexcept { chima_destroy_atlas_buff(_atlas); }

  AtlasBuff(const AtlasBuff&) = delete;
  AtlasBuff& operator=(const AtlasBuff&) = delete;

  AtlasBuff(AtlasBuff&& other) noexcept : _atlas(std::exchange(other._atlas, nullptr)) {}

  AtlasBuff& operator=(AtlasBuff&& other) noexcept {
    if (&other != this) {
      chima_destroy_atlas_buff(_atlas);
      _atlas = std::exchange(other._atlas, nullptr);
    }
    return *this;
  }

public:
  void clear() noexcept { chima_atlas_clear(_atlas); }

  Status append(const Image& image, uint32_t frametime = 0, std::string_view name = {}) noexcept {
    if (name.empty()) {
      return chima_atlas_append(_atlas, image.handle(), frametime, nullptr);
    }
    return chima_atlas_appendn(_atlas, image.handle(), frametime, name.data(), name.size());
  }

  Status append(const void* data, uint32_t width, uint32_t height, ImageDepth depth,
                uint32_t frametime = 0, std::string_view name = {}) noexcept {
    if (name.empty()) {
      return chima_atlas_append_data(_atlas, data, width, height, depth, frametime, nullptr);
    }
    return chima_atlas_append_datan(_atlas, data, width, height, depth, frametime, name.data(),
                                    name.size());
  }

  Status append_subimage(const Image& image, uint32_t x, uint32_t y, uint32_t width,
                         uint32_t height, uint32_t frametime = 0,
                         std::string_view name = {}) noexcept {
    if (name.empty()) {
      return chima_atlas_append_subimage(_atlas, image.handle(), x, y, width, height, frametime,
                                         nullptr);
    }
    return chima_atlas_append_subimagen(_atlas, image.handle(), x, y, width, height, frametime,
                                        name.data(), name.size());
  }

  Status append_subimage(const void* data, uint32_t x, uint32_t y, uint32_t width, uint32_t height,
                         uint32_t src_width_stride, ImageDepth depth, uint32_t frametime = 0,
                         std::string_view name = {}) noexcept {
    if (name.empty()) {
      return chima_atlas_append_subdata(_atlas, data, x, y, width, height, src_width_stride, depth,
                                        frametime, nullptr);
    }
    return chima_atlas_append_subdatan(_atlas, data, x, y, width, height, src_width_stride, depth,
                                       frametime, name.data(), name.size());
  }

  Status append(const ImageAnim& anim, std::string_view basename = {}) noexcept {
    if (basename.empty()) {
      return chima_atlas_append_anim(_atlas, anim.handle(), nullptr);
    }
    return chima_atlas_append_animn(_atlas, anim.handle(), basename.data(), basename.size());
  }

  chima_AtlasBuff handle() const noexcept { return _atlas; }

  chima_AtlasBuff release() noexcept { return std::exchange(_atlas, nullptr); }

  explicit operator bool() const noexcept { return _atlas != nullptr; }

private:
  chima_AtlasBuff _atlas;
};

class Spritesheet {
public:
  static Expected<Spritesheet> create(const AtlasBuff& atlas, ImageDepth depth,
                                      const SpritesheetOpts* opts = nullptr) noexcept {
    auto sheet = chima_create_sheet(atlas.handle(), depth, opts);
    if (auto res = CHIMA_CHECK(sheet); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, sheet};
  }

  static Expected<Spritesheet> load(std::string_view path) noexcept {
    auto sheet = chima_load_sheet_filen(path.data(), path.size());
    if (auto res = CHIMA_CHECK(sheet); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, sheet};
  }

  static Expected<Spritesheet> load(const void* data, size_t size) noexcept {
    auto sheet = chima_load_sheet_memory(data, size);
    if (auto res = CHIMA_CHECK(sheet); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, sheet};
  }

  static Expected<Spritesheet> load(const StreamFunc& func, void* src) noexcept {
    auto sheet = chima_load_sheet_stream(&func, src);
    if (auto res = CHIMA_CHECK(sheet); res != CHIMA_OK) {
      return {unexpect, res};
    }
    return {in_place, sheet};
  }

#ifdef CHIMA_INCLUDE_IOSTREAM
  static Expected<Spritesheet> load(std::istream& str) {
    const auto funcs = detail::make_istream_wrapper();
    return load(funcs, &str);
  }
#endif

public:
  Spritesheet() noexcept : _sheet(nullptr) {}

  explicit Spritesheet(chima_Spritesheet sheet) noexcept : _sheet(sheet) {}

  explicit Spritesheet(const AtlasBuff& atlas, ImageDepth depth,
                       const SpritesheetOpts* opts = nullptr) :
      Spritesheet(create(atlas, depth, opts).value()) {}

  explicit Spritesheet(std::string_view path) : Spritesheet(load(path).value()) {}

  explicit Spritesheet(const void* data, size_t size) : Spritesheet(load(data, size).value()) {}

  explicit Spritesheet(const StreamFunc& func, void* src) : Spritesheet(load(func, src).value()) {}

#ifdef CHIMA_INCLUDE_IOSTREAM
  explicit Spritesheet(std::istream& str) : Spritesheet(load(str).value()) {}
#endif

public:
  ~Spritesheet() noexcept { chima_destroy_sheet(_sheet); }

  Spritesheet(const Spritesheet&) = delete;
  Spritesheet& operator=(const Spritesheet&) = delete;

  Spritesheet(Spritesheet&& other) noexcept : _sheet(std::exchange(other._sheet, nullptr)) {}

  Spritesheet& operator=(Spritesheet&& other) noexcept {
    if (&other != this) {
      chima_destroy_sheet(_sheet);
      _sheet = std::exchange(other._sheet, nullptr);
    }
    return *this;
  }

public:
  Status write(std::string_view path, ImageFormat format = CHIMA_IMAGE_FORMAT_PNG) const noexcept {
    return chima_write_sheet_filen(_sheet, format, path.data(), path.size());
  }

  uint32_t width() const noexcept { return chima_sheet_width(_sheet); }

  uint32_t height() const noexcept { return chima_sheet_height(_sheet); }

  uint8_t channels() const noexcept { return chima_sheet_channels(_sheet); }

  void* data() const noexcept { return chima_sheet_data(_sheet); }

  ArrayView<const Sprite> sprites() const noexcept {
    if (!_sheet) {
      return {};
    }
    const Sprite* ptr = nullptr;
    size_t count = 0;
    if (chima_sheet_sprites(_sheet, &ptr, &count) != CHIMA_OK || !ptr) {
      return {};
    }
    return {ptr, count};
  }

  chima_Spritesheet handle() const noexcept { return _sheet; }

  chima_Spritesheet release() noexcept { return std::exchange(_sheet, nullptr); }

  explicit operator bool() const noexcept { return _sheet != nullptr; }

private:
  chima_Spritesheet _sheet;
};

inline void set_alloc(const Alloc& alloc) {
  chima_set_alloc(&alloc);
}

} // namespace chima

#endif // CHIMATOOLS_HPP

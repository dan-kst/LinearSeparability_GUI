#ifndef UNIQUE_TYPE_WRAP_HPP
#define UNIQUE_TYPE_WRAP_HPP

#include <nlohmann/json.hpp>

namespace Core
{

template <typename T, typename TAG> struct UniqueTypeWrap
{
  T value;

  // Default Constructor (Required for member initialization in classes)
  UniqueTypeWrap () = default;

  // Explicit value constructor
  explicit UniqueTypeWrap (T val) : value (std::move (val)) {}

  // Allow implicit conversion to the underlying type
  operator const T & () const { return value; }
  operator T & () { return value; }

  [[nodiscard]] auto
  operator->() -> T *
  {
    return &value;
  }
  [[nodiscard]] auto
  operator->() const -> const T *
  {
    return &value;
  }
};

// JSON Serialization Glue
template <typename T, typename TAG>
void
to_json (nlohmann::json &j, const UniqueTypeWrap<T, TAG> &p) //NOLINT
{
  j = p.value;
}

template <typename T, typename TAG>
void
from_json (const nlohmann::json &j, UniqueTypeWrap<T, TAG> &p) //NOLINT
{
  p.value = j.get<T> ();
}

} // namespace Core

#endif

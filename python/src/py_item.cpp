#include "nanobind/nanobind.h"
#include "nanobind/ndarray.h"
#include "nanobind/stl/optional.h"
#include "nanobind/stl/string.h"
#include "nanobind/stl/unordered_map.h"
#include "nanobind/stl/variant.h"
#include "nanobind/stl/vector.h"

#include "h5features/item.h"
#include "h5features/properties.h"
#include <memory>
#include <string>
#include <vector>

namespace nb = nanobind;
using namespace nb::literals;

nb::dict to_py(const h5features::properties &p);
h5features::properties from_py(const nb::dict &d);
h5features::properties::value_type from_py_value(const nb::handle obj, const std::string &name);

nb::dict to_py(const h5features::properties &props) {
  nb::dict d;
  for (const auto &[key, value] : props) {
    d[key.c_str()] = std::visit(
        [](const auto &v) -> nb::object {
          using T = std::decay_t<decltype(v)>;
          if constexpr (std::is_same_v<T, std::shared_ptr<h5features::properties>>) {
            return v ? nb::cast(to_py(*v)) : nb::none();
          } else if constexpr (std::is_same_v<T, std::vector<h5features::properties>>) {
            nb::list lst;
            for (const auto &p : v)
              lst.append(to_py(p));
            return lst;
          } else {
            return nb::cast(v);
          }
        },
        value);
  }
  return d;
}

h5features::properties from_py(const nb::dict &d) {
  h5features::properties props;
  for (const auto item : d) {
    if (not nb::isinstance<nb::str>(item.first)) {
      throw nb::type_error("property names must be str");
    }
    std::string key = nb::cast<std::string>(item.first);
    if (key.empty()) {
      throw nb::value_error("property names must not be empty");
    }
    props.set(key, from_py_value(item.second, key));
  }
  return props;
}

nb::builtin_exception property_error(const std::string &name, const std::string &message) {
  return nb::value_error(("cannot store property '" + name + "': " + message).c_str());
}

constexpr const char *list_error =
    "list elements must all be bool, all int (in the int32 range), all float, all str or all dict";

// Converts a list to a vector<T>, the elements are converted as nanobind does
template <class T> std::vector<T> from_py_list(const nb::list &lst, const std::string &name) {
  std::vector<T> values;
  if (not nb::try_cast<std::vector<T>>(lst, values)) {
    throw property_error(name, list_error);
  }
  return values;
}

template <class T> std::vector<T> from_py_array(const nb::handle obj) {
  const auto array = nb::cast<nb::ndarray<const T, nb::ndim<1>, nb::c_contig>>(obj);
  return {array.data(), array.data() + array.size()};
}

h5features::properties::value_type from_py_value(const nb::handle obj, const std::string &name) {
  if (nb::isinstance<nb::dict>(obj)) {
    return std::make_shared<h5features::properties>(from_py(nb::cast<nb::dict>(obj)));
  }
  if (nb::isinstance<nb::bool_>(obj)) {
    return nb::cast<bool>(obj);
  }
  if (nb::isinstance<nb::int_>(obj)) {
    int value;
    if (not nb::try_cast<int>(obj, value)) {
      throw property_error(name, "int out of the int32 range");
    }
    return value;
  }
  if (nb::isinstance<nb::float_>(obj)) {
    return nb::cast<double>(obj);
  }
  if (nb::isinstance<nb::str>(obj)) {
    return nb::cast<std::string>(obj);
  }
  nb::ndarray<nb::ro, nb::ndim<1>> array;
  if (nb::try_cast(obj, array, false)) {
    if (array.dtype() == nb::dtype<int>()) {
      return from_py_array<int>(obj);
    }
    if (array.dtype() == nb::dtype<double>()) {
      return from_py_array<double>(obj);
    }
  }
  if (nb::isinstance<nb::list>(obj)) {
    nb::list lst(obj);
    if (lst.size() == 0) {
      return std::vector<int>();
    }
    // the type of the first element gives the type of the list
    const auto &first = lst[0];
    if (nb::isinstance<nb::dict>(first)) {
      std::vector<h5features::properties> vp;
      vp.reserve(lst.size());
      for (const auto &el : lst) {
        if (not nb::isinstance<nb::dict>(el)) {
          throw property_error(name, list_error);
        }
        vp.push_back(from_py(nb::cast<nb::dict>(el)));
      }
      return vp;
    }
    bool all_bool = true;
    for (const auto &el : lst) {
      all_bool = all_bool and nb::isinstance<nb::bool_>(el);
    }
    if (all_bool) {
      return from_py_list<bool>(lst, name);
    }
    if (nb::isinstance<nb::int_>(first)) {
      return from_py_list<int>(lst, name);
    }
    if (nb::isinstance<nb::float_>(first)) {
      return from_py_list<double>(lst, name);
    }
    if (nb::isinstance<nb::str>(first)) {
      return from_py_list<std::string>(lst, name);
    }
    throw property_error(name, list_error);
  }
  throw property_error(name, "unsupported type " + nb::cast<std::string>(nb::type_name(obj.type())));
}

// Features given as float32 are stored as float32, others are converted to float64
h5features::features features_from_py(const nb::handle obj) {
  using precision = h5features::features::precision;
  nb::ndarray<nb::ro, nb::ndim<2>> array;
  if (nb::try_cast(obj, array, false) and array.dtype() == nb::dtype<float>()) {
    const auto features = nb::cast<nb::ndarray<const float, nb::ndim<2>, nb::c_contig>>(obj);
    return {std::vector<double>{features.data(), features.data() + features.size()}, features.shape(1), true,
            precision::float32};
  }
  nb::ndarray<const double, nb::ndim<2>, nb::c_contig> features;
  if (not nb::try_cast(obj, features)) {
    throw nb::type_error("features must be a 2D array of real numbers");
  }
  return {std::vector<double>{features.data(), features.data() + features.size()}, features.shape(1), true,
          precision::float64};
}

// The features as a numpy array of their precision
nb::object features_to_py(const h5features::features &features) {
  if (features.get_precision() == h5features::features::precision::float32) {
    auto *data = new std::vector<float>(features.data().begin(), features.data().end());
    const nb::capsule owner(data, [](void *ptr) noexcept { delete static_cast<std::vector<float> *>(ptr); });
    return nb::cast(nb::ndarray<nb::numpy, float, nb::ndim<2>, nb::c_contig>(data->data(),
                                                                             {features.size(), features.dim()}, owner));
  }
  return nb::cast(nb::ndarray<nb::numpy, double, nb::ndim<2>, nb::c_contig>(
                      const_cast<double *>(features.data().data()), {features.size(), features.dim()}),
                  nb::rv_policy::copy);
}

void init_item(nb::module_ &m) {
  nb::class_<h5features::item>(m, "Item")
      .def(
          "__init__",
          [](h5features::item *t, const std::string &name, const nb::handle features,
             const nb::ndarray<const double, nb::c_contig> &times, std::optional<nb::dict> properties) {
            const auto props = properties ? from_py(*properties) : h5features::properties();
            const auto cfeatures = features_from_py(features);
            if (times.ndim() == 1) {
              const h5features::times ctimes{std::vector<double>{times.data(), times.data() + times.size()},
                                             h5features::times::get_format(1), true};
              new (t) h5features::item(name, cfeatures, ctimes, props);
            } else if (times.ndim() == 2) {
              const h5features::times ctimes{std::vector<double>{times.data(), times.data() + times.size()},
                                             h5features::times::get_format(times.shape(1)), true};
              new (t) h5features::item(name, cfeatures, ctimes, props);
            } else {
              throw nb::type_error("Expected a 1D or 2D ndarray for times.");
            }
          },
          "name"_a, "features"_a, "times"_a, "properties"_a = nb::none(),
          nb::sig("def __init__(self, name: str, features: numpy.typing.NDArray[numpy.floating[typing.Any] | "
                  "numpy.integer[typing.Any]], times: numpy.typing.NDArray[numpy.floating[typing.Any] | "
                  "numpy.integer[typing.Any]], properties: dict[str, typing.Any] | None = None) -> None"),
          "Handle the features of a single item (e.g. a speech signal).")
      .def("__eq__", &h5features::item::operator==, nb::is_operator(), "other"_a,
           nb::sig("def __eq__(self, other: object) -> bool"))
      .def("__ne__", &h5features::item::operator!=, nb::is_operator(), "other"_a,
           nb::sig("def __ne__(self, other: object) -> bool"))
      .def_prop_ro("name", &h5features::item::name, "The name of the item.")
      .def_prop_ro("dim", &h5features::item::dim, "The dimension of the features.")
      .def_prop_ro("size", &h5features::item::size, "The number of vectors in the features.")
      .def_prop_ro(
          "properties", [](const h5features::item &self) { return to_py(self.properties()); },
          nb::for_getter(nb::sig("def properties(self) -> dict[str, typing.Any]")), "The item's properties.")
      .def(
          "features", [](const h5features::item &self) { return features_to_py(self.features()); },
          nb::sig("def features(self) -> numpy.typing.NDArray[numpy.float32] | numpy.typing.NDArray[numpy.float64]"),
          "The item's features, as float32 if given or stored as float32, else as float64.")
      .def(
          "times",
          [](const h5features::item &self) {
            const auto &ctimes = self.times();
            return nb::ndarray<nb::numpy, double, nb::ndim<2>, nb::c_contig>(const_cast<double *>(ctimes.data().data()),
                                                                             {ctimes.size(), ctimes.dim()});
          },
          "The item's timestamps.")
      .def("__repr__", [](const h5features::item &self) {
        return nb::str("Item(name={}, size={}, dim={})").format(self.name(), self.size(), self.dim());
      });
}

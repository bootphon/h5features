#include "h5features/details/properties_reader.h"
#include <string>
#include <vector>

void read_properties_scalar(h5features::properties &props, const std::string &name, const hdf5::Attribute &attribute) {
  switch (attribute.getDataType().getClass()) {
  case hdf5::DataTypeClass::Integer: {
    int value;
    attribute.read(value);
    props.set(name, value);
    break;
  }
  case hdf5::DataTypeClass::Float: {
    double value;
    attribute.read(value);
    props.set(name, value);
    break;
  }
  case hdf5::DataTypeClass::String: {
    std::string value;
    attribute.read(value);
    props.set(name, value);
    break;
  }
  case hdf5::DataTypeClass::Enum: {
    bool value;
    attribute.read(value);
    props.set(name, value);
    break;
  }
  default: {
    throw h5features::exception("failed to read properties");
    break;
  }
  }
}

bool is_bool_vector(const hdf5::DataSet &dataset) {
  if (not dataset.hasAttribute("type")) {
    return false;
  }
  std::string type;
  dataset.getAttribute("type").read(type);
  return type == "bool";
}

void read_properties_vector(h5features::properties &props, const std::string &name, const hdf5::DataSet &dataset) {
  switch (dataset.getDataType().getClass()) {
  case hdf5::DataTypeClass::Integer: {
    std::vector<int> value;
    dataset.read(value);
    if (is_bool_vector(dataset)) {
      props.set(name, std::vector<bool>(value.begin(), value.end()));
    } else {
      props.set(name, value);
    }
    break;
  }
  case hdf5::DataTypeClass::Float: {
    std::vector<double> value;
    dataset.read(value);
    props.set(name, value);
    break;
  }
  case hdf5::DataTypeClass::String: {
    std::vector<std::string> value;
    dataset.read(value);
    props.set(name, value);
    break;
  }
  default: {
    throw h5features::exception("failed to read properties");
    break;
  }
  }
}

// The name of the i-th element of a vector of properties, see properties_writer.cpp
std::string properties_vector_element(const std::string &name, std::size_t index) {
  return name + "__" + std::to_string(index) + "$$";
}

// True if the group stores a vector of properties: it is not empty, has no
// attributes and its objects are exactly the groups "name__0$$" to "name__<n-1>$$"
bool is_properties_vector(const hdf5::Group &group, const std::string &name) {
  const std::size_t size = group.getNumberObjects();
  if (size == 0 or group.getNumberAttributes() != 0) {
    return false;
  }
  for (std::size_t i = 0; i < size; ++i) {
    const auto element = properties_vector_element(name, i);
    if (not group.exist(element) or group.getObjectType(element) != hdf5::ObjectType::Group) {
      return false;
    }
  }
  return true;
}

h5features::properties h5features::details::read_properties(const hdf5::Group &group) {
  // fill it with the read properties
  h5features::properties properties;
  // read all the attributes (correspond to scalar values (bool, int, double) or strings)
  for (const auto &name : group.listAttributeNames()) {
    read_properties_scalar(properties, name, group.getAttribute(name));
  }

  for (const auto &name : group.listObjectNames()) {
    switch (group.getObjectType(name)) {
    // read dataset (corresponds to vector of int or double)
    case hdf5::ObjectType::Dataset: {
      read_properties_vector(properties, name, group.getDataSet(name));
      break;
    }
    // recursive read of nested properties
    case hdf5::ObjectType::Group: {
      auto new_grp = group.getGroup(name);
      if (is_properties_vector(new_grp, name)) {
        // read the elements in index order: HDF5 lists the groups sorted by
        // name, so "name__10$$" would come before "name__2$$"
        std::vector<h5features::properties> props;
        for (std::size_t i = 0; i < new_grp.getNumberObjects(); ++i) {
          props.push_back(read_properties(new_grp.getGroup(properties_vector_element(name, i))));
        }
        properties.set(name, props);
      } else {
        properties.set(name, read_properties(new_grp));
      }
      break;
    }
    default: {
      throw h5features::exception("failed to read properties");
      break;
    }
    }
  }

  return properties;
}

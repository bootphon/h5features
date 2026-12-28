#include "nanobind/nanobind.h"
#include "nanobind/stl/filesystem.h"
#include "nanobind/stl/string.h"
#include "nanobind/stl/vector.h"

#include "h5features/item.h"
#include "h5features/version.h"
#include "h5features/writer.h"
#include <filesystem>
#include <string>
#include <vector>

namespace nb = nanobind;
using namespace nb::literals;

void init_writer(nb::module_ &m) {
  nb::class_<h5features::writer>(m, "Writer")
      .def(
          "__init__",
          [](h5features::writer *t, std::filesystem::path &filename, const std::string &group, bool overwrite,
             bool compress, h5features::version version) {
            new (t) h5features::writer(filename.string(), group, overwrite, compress, version);
          },
          "filename"_a, nb::kw_only(), "group"_a = "features", "overwrite"_a = false, "compress"_a = false,
          "version"_a = h5features::current_version,
          "Write :py:class:`.Item` instances to an HDF5 file.\n\n"
          "float32 features are stored as float32 in version 2.0 only, as float64 in the previous ones.")
      .def(
          "write", [](h5features::writer &self, const h5features::item &item) { return self.write(item); }, "item"_a,
          "Write an :py:class:`.Item` to disk.")
      .def(
          "write",
          [](h5features::writer &self, const std::vector<h5features::item> &items) {
            return self.write(items.begin(), items.end());
          },
          "items"_a, "Write a sequence of :py:class:`.Item` to disk.")
      .def("close", &h5features::writer::close, "Close the file, any further write raises an error.")
      .def_prop_ro("closed", &h5features::writer::closed, "True if the writer is closed.")
      .def(
          "__enter__", [](h5features::writer &self) -> h5features::writer & { return self; }, nb::rv_policy::reference)
      .def(
          "__exit__", [](h5features::writer &self, nb::args) { self.close(); },
          nb::sig("def __exit__(self, *args: object) -> None"), "Close the file when leaving the ``with`` block.")
      .def_prop_ro("version", &h5features::writer::version, "The h5features format :py:class:`.Version` being written.")
      .def_prop_ro("filename", &h5features::writer::filename, "The HDF5 file name.")
      .def_prop_ro("groupname", &h5features::writer::groupname, "The HDF5 group name.")
      .def("__repr__", [](const h5features::writer &self) {
        return nb::str("Writer(filename={}, groupname={})").format(self.filename(), self.groupname());
      });
}

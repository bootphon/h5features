.. _changelog:

Changelog
=========

.. note::

   * Releases versions follow `semantic versioning <https://semver.org>`_.

   * The different releases are all downloadable from `github
     <https://github.com/bootphon/h5features/releases>`_.


h5features-2.1.0
----------------

* Features can be stored as float32: ``features::precision`` in C++, and float32
  arrays given to ``Item`` in Python, which are read back as float32. Readers of
  previous versions read them as float64. Only for the file format 2.0: the
  formats 1.1 and 1.2 always store float64.

* Lists of bool in properties are read back as bool instead of int. Previous
  versions still read them as int.

* ``Writer.close()``, ``Writer.closed`` and ``with Writer(...) as writer:`` (and
  ``writer::close()`` in C++).

* Pre-built wheels for Linux arm64, Linux with musl, macOS x86-64 and Windows
  arm64. The Linux wheels require glibc 2.28 instead of 2.34, the macOS ones
  macOS 11 instead of 14.

* Wheels are built with cibuildwheel, and bundle HDF5 2.3.1 on Linux and macOS.
  Update HighFive to 3.3.0, nanobind to 3.1 and scikit-build-core to 1.2.

* Bug fixes:

  * a list of more than 10 dicts in properties was read back out of order,

  * an empty list in properties could not be written with compression on,

  * ``Item``, ``Reader`` and ``Writer`` instances were never freed when built
    with nanobind 2.13 or later, so their files remained open,

  * a strided array in properties, such as ``x[::2]``, was stored with wrong
    values,

  * read-only arrays in properties were rejected,

  * comparing an ``Item`` with an object of another type raised ``TypeError``,

  * 1D times written in versions 1.1 and 1.2 could not be read back,

  * writing in an existing but empty group ignored the requested version,

  * ``Reader.items()`` and ``Reader.read_all()`` did not find the items with a
    ``/`` in their name in the file format 2.0,

  * type stubs: comparing an ``Item`` with an object of another type and giving
    arrays of integers or float32 are accepted, properties are ``dict[str, Any]``,

  * the bindings did not compile with Python 3.15 and GCC.

* Clearer errors on properties that cannot be stored: ``ValueError`` naming the
  property, ``TypeError`` for keys that are not str, instead of ``RuntimeError:
  std::bad_cast``.

h5features-2.0.0
----------------

* **Breaking change**: Complete rewrite of the codebase in C++ using HighFive, with
  Python bindings using nanobind and built with scikit-build-core.

* The Python API is made of four classes: ``Item``, ``Reader``, ``Writer`` and
  ``Version``. There is no top-level functions like ``h5features.write`` or
  ``h5features.read`` anymore.

* The Python package is distributed with wheels on PyPI only, the conda channel will not
  be updated anymore.

* The documentation is available at: https://docs.cognitive-ml.fr/h5features.


h5features-1.3.3
----------------

* Improvements in automatic deployment to `pypi
  <https://pypi.org/project/h5features/>`_ and `conda
  <https://anaconda.org/CoML/h5features>`_.


h5features-1.3.2
----------------

* Bugfix: no more size limitation on properties.

* properties are now exposed at the top-level (legacy)
  ``h5features.write`` and ``h5features.read`` functions.


h5features-1.3.1
----------------

* Bugfix: properties are now appendable to an existing group.

* Bugfix: fixed issue
  `#5 <https://github.com/bootphon/h5features/issues/5>`_.


h5features-1.3
--------------

* Add an optional properties field in the dataset to store a
  dictionary of various entries (basically features parameters).

* ``chunk_size`` is automatically computed by default in the writer.

* New optional compression in ``h5features.Writer``.


h5features-1.2.2
----------------

* Bugfix: broken test on python-3.6.3.

* Bugfix: missing files in MANIFEST.in for installation with `pip
  install h5features`.


h5features-1.2.1
----------------

* The script ``convert2h5features`` is now installed by the setup
  script.


h5features-1.2
--------------

* **Breaking change** Labels associated with features data must be
  sorted in increasing order. This is convenient to use with
  timestamps and improve reading huge datasets with long labels.

* **Breaking change** Appending new data to an existing item is no
  more allowed.

  Suppose a h5f file with 3 items ``['a', 'b', 'c']``, in 1.1 it was
  possible to append 3 items ``['c', 'd', 'e']``, giving a file with
  the 5 items ``['a', 'b', 'c', 'd', 'e']``, where the item ``'c'``
  being the concatenation of original and appended data. That facility
  was messy and is removed in 1.2.

* Bugfix when writing unidimensional features

* Bugfix when reading from time/to time in Reader

* Safely overwrite existing groups in h5features files with mode='w'

* Now more than 100 test cases


h5features-1.1
--------------

The main goal of the 1.1 release is to provide a better, safer and
clearer code than previous release without changing the front-end
API.

* **Object oriented refactoring**

    An object oriented architecture have been coded. The main entry
    classes are Data, Reader and Writer.

* **Distinct overwrite/append mode**

    Appending to an existing file is now optional. This allow minor
    optimizations but that make sense when data is big.

* **Change in the HDF5 file structure**

    With *group* as the h5features root in a HDF5 file, the structure
    evolved from *group/[files, times, features, file_index]* to
    *group/[items, labels, features, index]*. These changes are done
    for clarity and consistency with code and usage.

* **Change in times/labels**

    You can now write 2D labels to h5features.

* **Test suite**

    The project is now endowed with a `pytest`_ suite of more than 50 unit
    tests.

* **Improved documentation**

    This is what you are reading now!


h5features-1.0
--------------

Over the previous development release (0.1), the 1.0 release changes
the underlying HDF5 file structure, add a *version* attribute and
improve the index facilities.

.. _pytest: http://www.pytest.org

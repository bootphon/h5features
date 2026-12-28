from pathlib import Path

import numpy as np
import pytest

from h5features import Item, Reader, Version, Writer


def test_read_write(tmpdir: Path) -> None:
    filename = str(tmpdir / "test.h5f")

    array = np.ones((9, 1))
    array[1:3,] = 0
    times = np.vstack((np.arange(9), np.arange(9) + 1)).T.astype(np.float64)
    props = {
        "int": 1,
        "double": 1.0,
        "bool": True,
        "string": "str",
        "list of string": ["str1", "str2"],
        "list of int": [1, 2, 3],
        "list of double": [1.0, 2.0, 3.0],
        "list of properties": [
            {
                "int ": 1,
                "double": 1.0,
                "bool": True,
                "string": "str",
                "list of string": ["str1", "str2"],
                "list of int": [1, 2, 3],
                "list of double": [1.0, 2.0, 3.0],
            },
            {
                "int ": 1,
                "double": 1.0,
                "bool": True,
                "string": "str",
                "list of string": ["str1", "str2"],
                "list of int": [1, 2, 3],
                "list of double": [1.0, 2.0, 3.0],
                "dict": {
                    "int ": 1,
                    "double": 1.0,
                    "bool": True,
                    "string": "str",
                    "list of string": ["str1", "str2"],
                    "list of int": [1, 2, 3],
                    "list of double": [1.0, 2.0, 3.0],
                },
            },
        ],
        "dict": {
            "int ": 1,
            "double": 1.0,
            "bool": True,
            "string": "str",
            "list of string": ["str1", "str2"],
            "list of int": [1, 2, 3],
            "list of double": [1.0, 2.0, 3.0],
        },
    }
    item1 = Item("item1", array, times, props)
    item2 = Item("item2", array, times, {})

    writer = Writer(filename, group="group", overwrite=False, compress=True, version=Version.v2_0)
    assert writer.filename == filename
    assert writer.groupname == "group"
    writer.write(item1)
    writer.write(item2)
    assert Reader.list_groups(filename) == ["group"]

    reader = Reader(filename, group="group")
    assert reader.items() == ["item1", "item2"]

    it = reader.read(reader.items()[0])
    assert np.all(array == np.array(it.features()))
    assert item1 == it
    assert it.properties == item1.properties

    it = reader.read_partial(reader.items()[0], np.float64(1), np.float64(3))
    assert np.all(array[1:3, :] == np.array(it.features()))
    assert np.all(array[1:3, :] == np.zeros((2, 1000)))
    assert np.all(array[[0, 3, 4, 5, 6, 7, 8]] == np.ones((7, 1)))
    assert item1 != it
    assert filename == reader.filename
    assert reader.groupname == "group"
    assert reader.version == Version.v2_0

    all_items = reader.read_all()
    assert len(all_items) == 2
    assert isinstance(all_items, list)
    assert all_items[0] == item1
    assert all_items[1] == item2


@pytest.mark.parametrize("compress", [True, False])
def test_properties_roundtrip(tmpdir: Path, compress: bool) -> None:  # noqa: FBT001
    filename = str(tmpdir / "test.h5f")
    props = {
        # more than 10 elements, read back in order
        "list of properties": [{"index": i} for i in range(12)],
        # an empty list is not compressed
        "empty list": [],
        "list of bool": [True, False, True],
        # not a list of properties, though named like its elements
        "dict": {"dict__0$$": {"a": 1}, "dict__2$$": {"a": 2}},
    }
    item = Item("item", np.ones((2, 4)), np.arange(2.0), props)

    with Writer(filename, compress=compress) as writer:
        writer.write(item)
    assert writer.closed

    properties = Reader(filename).read("item").properties
    assert properties == props
    assert all(isinstance(value, bool) for value in properties["list of bool"])  # True == 1


def test_writer_close(tmpdir: Path) -> None:
    filename = str(tmpdir / "test.h5f")
    item = Item("item", np.ones((2, 4)), np.arange(2.0))

    writer = Writer(filename)
    assert not writer.closed
    writer.write(item)
    writer.close()
    assert writer.closed
    writer.close()  # no-op

    with pytest.raises(RuntimeError, match="writer is closed"):
        writer.write(item)

    # the file is closed, it can be opened again
    with Writer(filename) as writer:
        writer.write(Item("item2", np.ones((2, 4)), np.arange(2.0)))
    assert sorted(Reader(filename).items()) == ["item", "item2"]


@pytest.mark.parametrize("compress", [True, False])
def test_float32(tmpdir: Path, rng: np.random.Generator, compress: bool) -> None:  # noqa: FBT001
    filename = str(tmpdir / "test.h5f")
    data = rng.standard_normal((300, 4)).astype(np.float32)
    times = np.arange(300.0)

    # float32 features are kept as float32, Fortran order included
    for features in (data, np.asfortranarray(data)):
        assert Item("item", features, times).features().dtype == np.float32

    # so are read-only arrays
    readonly = data.copy()
    readonly.flags.writeable = False
    assert Item("item", readonly, times).features().dtype == np.float32

    # other dtypes are converted to float64
    for dtype in (np.float64, np.int32, np.float16):
        assert Item("item", data.astype(dtype), times).features().dtype == np.float64

    with Writer(filename, compress=compress) as writer:
        writer.write(Item("f32", data, times))
        writer.write(Item("f64", data.astype(np.float64), times))

    reader = Reader(filename)
    for name, dtype in (("f32", np.float32), ("f64", np.float64)):
        features = reader.read(name).features()
        assert features.dtype == dtype
        assert np.array_equal(features, data)
        assert reader.read(name) == Item(name, data.astype(dtype), times)

    partial = reader.read_partial("f32", 10.0, 20.0).features()
    assert partial.dtype == np.float32
    assert np.array_equal(partial, data[10:21])


@pytest.mark.parametrize("version", [Version.v1_1, Version.v1_2, Version.v2_0])
def test_times_1d(tmpdir: Path, version: Version) -> None:
    filename = str(tmpdir / "test.h5f")
    items = [Item(name, np.ones((4, 2)), np.arange(4.0) + i) for i, name in enumerate(("item1", "item2"))]
    with Writer(filename, version=version) as writer:
        writer.write(items)

    reader = Reader(filename)
    assert reader.read_all() == items
    assert np.array_equal(reader.read_partial("item2", 2, 3).times(), [[2], [3]])


@pytest.mark.parametrize("version", [Version.v1_1, Version.v1_2, Version.v2_0])
def test_nested_items(tmpdir: Path, version: Version) -> None:
    filename = str(tmpdir / "test.h5f")
    properties = {} if version == Version.v1_1 else {"features": [1, 2], "dict": {"times": [1.0]}}
    names = ["a", "a/b", "c/d/e", "c/f", "g"]
    items = [Item(name, np.ones((2, 4)) * i, np.arange(2.0), properties) for i, name in enumerate(names)]
    with Writer(filename, version=version) as writer:
        writer.write(items)

    reader = Reader(filename)
    assert reader.items() == names
    assert [item.name for item in reader.read_all()] == names
    assert all(np.array_equal(reader.read(item.name).features(), item.features()) for item in items)

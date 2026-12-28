import numpy as np
import pytest

from h5features import Item


@pytest.fixture
def item() -> Item:
    features = np.ones((2, 4))
    times = np.vstack((np.arange(2), np.arange(2) + 1)).T.astype(np.float64)
    name = "Test"
    properties = {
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

    return Item(name, features, times, properties)


def test_properties(item: Item) -> None:
    props = item.properties
    assert props["int"] == 1
    assert props["bool"]
    assert props["double"] == 1.0
    assert props["string"] == "str"
    assert props["list of string"] == ["str1", "str2"]
    assert props["list of int"] == [1, 2, 3]
    assert props["list of double"] == [1.0, 2.0, 3.0]
    assert props["dict"] == {
        "int ": 1,
        "double": 1.0,
        "bool": True,
        "string": "str",
        "list of string": ["str1", "str2"],
        "list of int": [1, 2, 3],
        "list of double": [1.0, 2.0, 3.0],
    }
    assert props["list of properties"] == [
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
        },
    ]

    assert item.properties != {}


def test_no_properties() -> None:
    features = np.ones((1, 4))
    times = np.asarray([0]).reshape(-1, 1)
    name = "Test"
    properties = {}
    item = Item(name, features, times, properties)
    assert item.properties == {}


@pytest.mark.parametrize(
    ("properties", "error", "match"),
    [
        ({"": 1}, ValueError, "property names must not be empty"),
        ({"a": 2**31}, ValueError, "'a': int out of the int32 range"),
        ({"a": [1, 2**31]}, ValueError, "'a': list elements must all be"),
        ({"a": [1, 2.5]}, ValueError, "'a': list elements must all be"),
        ({"a": [{"b": 1}, 2]}, ValueError, "'a': list elements must all be"),
        ({"a": [None]}, ValueError, "'a': list elements must all be"),
        ({"a": {"b": None}}, ValueError, "'b': unsupported type NoneType"),
    ],
)
def test_invalid_properties(properties: dict, error: type, match: str) -> None:
    with pytest.raises(error, match=match):
        Item("item", np.ones((2, 4)), np.arange(2.0), properties)


@pytest.mark.parametrize("dtype", [np.int32, np.float64])
def test_array_properties(dtype: type) -> None:
    array = np.arange(10, dtype=dtype)
    readonly = array.copy()
    readonly.flags.writeable = False
    for value in (array, array[::2], array[::-1], readonly):
        item = Item("item", np.ones((2, 4)), np.arange(2.0), {"array": value})
        assert item.properties == {"array": value.tolist()}


@pytest.mark.parametrize(
    ("values", "expected"), [([True, False], bool), ([1, 0], int), ([True, 0], int), ([1, False], int)]
)
def test_bool_list(values: list, expected: type) -> None:
    result = Item("item", np.ones((2, 4)), np.arange(2.0), {"values": values}).properties["values"]
    assert result == values
    assert all(type(value) is expected for value in result)

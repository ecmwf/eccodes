.. SPDX-FileCopyrightText: 2005- European Centre for Medium-Range Weather Forecasts (ECMWF)
.. SPDX-License-Identifier: Apache-2.0

Using the ``eccodes`` Crate
===========================

The code on this page is quoted from the examples of the ``eccodes`` crate;
:ref:`content/rust/building:Running the Examples` says how to run them. The
methods of each type are listed on `docs.rs <https://docs.rs/eccodes>`_.

Reading Files
-------------

Most programs start by opening a GRIB file and looping over its messages.
The example opens a file of three fields, counts them and prints two keys of
each, then reads the same file again through a ``BufReader``.
``GribFile::open`` fails at once when the path is not an existing file.
Messages come in file order. ``messages_from`` reads from any
``std::io::Read``; wrap a socket or a raw file in a ``BufReader``, since the
library scans for the start of a message a byte at a time:

.. literalinclude:: ../../../rust/crates/eccodes/examples/messages.rs
   :language: rust
   :start-after: // [read]
   :end-before: // [end read]
   :dedent:

``BufrFile`` reads BUFR the same way and ``AnyFile`` reads a file of mixed
products as ``Message``, whose ``kind`` reports what each one is.

Keys
----

Keys are the named values in a message, ``shortName`` or ``step`` for
instance. The C library has one getter per value type and the caller has to
know which to call; ``get`` picks it from the type you ask for, so
``get::<i64>`` and ``get::<String>`` read the same key two ways and
``Option<T>`` turns an absent key into ``None``. ``key`` inspects a key
without reading its value, useful for the size of ``values`` before decoding
it. ``keys`` lists the keys of a namespace. The example reads four keys of a
sample message as four types, inspects ``values`` and lists the ``ls``
namespace, the keys ``grib_ls`` prints:

.. literalinclude:: ../../../rust/crates/eccodes/examples/messages.rs
   :language: rust
   :start-after: // [keys]
   :end-before: // [end keys]
   :dedent:

Writing Messages
----------------

Encoding a field means taking a sample message and setting its keys and
values; the sample supplies everything the program does not set, the grid
included. A new message starts from one of the library's samples, ``GRIB2``
or ``GRIB1``. ``set`` writes a key, ``set_values`` the data section and
``write_to`` the encoded bytes to any ``std::io::Write``. The example sets
the originating centre, the parameter (``2t``, two-metre temperature), the
date and the forecast step, fills every point with one value and writes the
message to a file:

.. literalinclude:: ../../../rust/crates/eccodes/examples/write.rs
   :language: rust
   :start-after: // [write]
   :end-before: // [end write]
   :dedent:

``to_vec`` gives the encoded bytes and ``from_bytes`` makes a message from
bytes held in memory; ``try_clone`` copies a message so the copy can be
edited on its own:

.. literalinclude:: ../../../rust/crates/eccodes/examples/write.rs
   :language: rust
   :start-after: // [bytes]
   :end-before: // [end bytes]
   :dedent:

A point without data is coded through the bitmap, the per-point flags that
say where the field has data: write the sentinel
``missing::F64`` as its value, with ``missingValue`` set to the sentinel and
``bitmapPresent`` on. Reading the values back gives the sentinel at those
points, which ``missing::is_f64`` detects:

.. literalinclude:: ../../../rust/crates/eccodes/examples/write.rs
   :language: rust
   :start-after: // [missing]
   :end-before: // [end missing]
   :dedent:

Grids
-----

A GRIB field is a data section in the grid's scanning order plus the keys
that describe the grid, from which the library computes the coordinates of
each point. ``values`` returns the data section in that order.
``grid_points`` walks the grid with the value at each point and
``grid_positions`` walks the coordinates alone, leaving the data section
undecoded:

.. literalinclude:: ../../../rust/crates/eccodes/examples/grid.rs
   :language: rust
   :start-after: // [grid]
   :end-before: // [end grid]
   :dedent:

Nearest Points
--------------

To read a field at a station rather than on its grid, ask for the grid
points nearest a latitude and longitude. ``nearest`` prepares a search over
the message's geometry; keep it for several queries on the same message.
``find`` returns the four grid points
around a position, with the value and the distance in kilometres;
``find_each`` returns the single nearest point to each of several positions:

.. literalinclude:: ../../../rust/crates/eccodes/examples/grid.rs
   :language: rust
   :start-after: // [nearest]
   :end-before: // [end nearest]
   :dedent:

Indexes
-------

Picking a few messages out of a large file by their key values is what an
index is for. An ``Index`` records, for a set of keys, which messages of one
or more files hold each value. ``values`` lists the distinct values of a
key, ``select`` narrows the selection one key at a time and ``messages``
reads the matching messages. Every key of the index needs a selected value
before ``messages``. The example indexes a three-field file on ``shortName``
and ``step`` and reads the one field with both values set:

.. literalinclude:: ../../../rust/crates/eccodes/examples/index.rs
   :language: rust
   :start-after: // [index]
   :end-before: // [end index]
   :dedent:

Multi-field Messages
--------------------

GRIB2 allows several fields in one message, sharing the header and
repeating sections 4 to 7 per field; some producers write wind components
that way. ``GribMultiField`` collects fields into such a message. Reading it
back, a file yields one message by default and one message per field with
``multi_field`` on. The example writes three steps as one message and reads
them back both ways:

.. literalinclude:: ../../../rust/crates/eccodes/examples/multi.rs
   :language: rust
   :start-after: // [multi]
   :end-before: // [end multi]
   :dedent:

BUFR
----

A BUFR message carries observation reports, its subsets: a header, the
descriptors that say which quantities each subset holds and the packed
data. One is built from the ``BUFR4`` sample by setting the number of
subsets, the descriptors and the data keys, then the ``pack`` key, which
encodes the data section. The descriptor ``301011`` in the example is the
WMO sequence for year, month and day:

.. literalinclude:: ../../../rust/crates/eccodes/examples/bufr.rs
   :language: rust
   :start-after: // [encode]
   :end-before: // [end encode]
   :dedent:

Reading one back, the header keys are available at once and the data keys
only after ``unpack``. An attribute of a data key, its units for instance,
is read with ``->``:

.. literalinclude:: ../../../rust/crates/eccodes/examples/bufr.rs
   :language: rust
   :start-after: // [decode]
   :end-before: // [end decode]
   :dedent:

Logging
-------

The C library writes diagnostics of its own, to stderr unless told
otherwise. ``Library::set_logging(Logging::Rust)`` routes them through the
``log`` crate under the target ``eccodes``; ``set_log_handler`` takes a
closure instead:

.. literalinclude:: ../../../rust/crates/eccodes/examples/errors.rs
   :language: rust
   :start-after: // [logging]
   :end-before: // [end logging]
   :dedent:

Errors
------

Fallible calls return ``eccodes::Result``. On an error, ``code`` gives the
``Code`` the C library returned and ``key`` and ``path`` what the call was
about. ``code`` is ``None`` when the failure happened in Rust, an I/O error
or a string that could not be converted; ``io_error`` returns the I/O
error:

.. literalinclude:: ../../../rust/crates/eccodes/examples/errors.rs
   :language: rust
   :start-after: // [errors]
   :end-before: // [end errors]
   :dedent:

Threads
-------

``GribFile``, ``BufrFile`` and ``AnyFile`` are ``Send`` and ``Sync``.

``Message``, ``Index`` and ``GribMultiField`` are ``Send`` but not ``Sync``.

The iterators, ``Messages``, ``Keys``, ``GridPoints``, ``GridPositions``
and ``Nearest``, are neither.

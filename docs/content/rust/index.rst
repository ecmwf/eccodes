.. SPDX-FileCopyrightText: 2005- European Centre for Medium-Range Weather Forecasts (ECMWF)
.. SPDX-License-Identifier: Apache-2.0

.. _Rust_Introduction:

Rust Interface
==============

:Version: |version|

ecCodes is ECMWF's library for GRIB and BUFR, the two WMO formats in which
meteorological fields and observations are exchanged: it decodes and encodes
messages key by key. The Rust interface lives in the ``rust/`` directory of
the eccodes repository and calls the ecCodes C library. This chapter is for
developers writing applications against the crates; the `ecCodes
documentation <https://confluence.ecmwf.int/display/ECC/ecCodes+Home>`_
describes the library itself.

``eccodes`` is the crate applications depend on; it gives the C library a
Rust API, with files of messages, keys read and written by name and typed by
the value asked for, indexes and grids. ``eccodes-sys`` builds or links the
C library underneath it.

The crate version is the version of the ecCodes release it builds: from
crates.io, a vendored build downloads that release. A build against an
installed ecCodes accepts 2.34.0 or later.

.. note::

   ``eccodes`` is the safe layer: ownership, lifetimes and ``Result`` stand
   in for the C library's handles and status codes. ``eccodes-sys`` exposes
   those handles and codes as raw pointers and integers, so every call into
   it is ``unsafe``. It goes into a ``Cargo.toml`` only to switch on a build
   option of the C library (:doc:`building`).

Terms
-----

The pages of this chapter use the vocabulary of ecCodes.

message
   The unit ecCodes reads and writes, a self-describing run of bytes with
   its own header and length. A GRIB message is one field; a BUFR message
   holds one or more observation reports, its subsets.

product
   The format of a message, GRIB or BUFR.

key
   A named value inside a message, such as ``shortName`` or ``values``,
   read and written by name. Many keys are computed from the coded bits
   rather than stored, so a message has many more keys than it stores. The
   `GRIB Keys <https://confluence.ecmwf.int/display/ECC/GRIB+Keys>`_ page
   of the ecCodes documentation describes them.

namespace
   A named subset of a message's keys, ``ls``, ``mars``, ``time`` or
   ``geography`` for instance, for listing a message's metadata without
   naming every key.

sample
   A complete, valid message shipped with the library, such as ``GRIB2`` or
   ``BUFR4``. A new message starts from a sample and has its keys set.

index
   A table over the messages of one or more files by the values of a few
   keys, for picking messages out without reading the files through.

Coverage
--------

.. list-table::
   :widths: 32 33 35
   :header-rows: 1

   * - Rust
     - C
     - Notes
   * - ``eccodes::GribFile``, ``BufrFile``, ``AnyFile``
     - ``codes_handle_new_from_file``, ``codes_count_in_filename``,
       ``codes_extract_offsets_malloc``
     - Open a file of one product and walk its messages, count them or
       index their offsets; read messages from any ``std::io::Read``
   * - ``eccodes::Message``, ``GribMessage``, ``BufrMessage``
     - ``codes_handle``, ``codes_get_*``, ``codes_set_*``
     - Read and write the keys and data of one message, with the getter
       chosen by the Rust type
   * - ``eccodes::Key``
     - ``codes_is_defined``, ``codes_is_missing``, ``codes_get_native_type``,
       ``codes_get_size``
     - Whether a key is defined or missing, its type and its array length,
       before reading its value
   * - ``eccodes::KeysQuery``, ``Keys``
     - ``codes_keys_iterator_*``
     - List the keys of a namespace
   * - ``eccodes::Index``
     - ``codes_index_*``
     - Find the messages of one or more files that have given key values
   * - ``GribMessage::grid_points``, ``grid_positions``, ``data_points``
     - ``codes_grib_iterator_*``, ``codes_grib_get_data``
     - Walk the grid of a field with the coordinates and value of each point
   * - ``eccodes::Nearest``
     - ``codes_grib_nearest_*``
     - The grid points nearest to a latitude and longitude, with their
       values
   * - ``eccodes::GribMultiField``
     - ``codes_grib_multi_*``
     - Pack several GRIB2 fields into one message
   * - ``BufrMessage::unpack``, ``copy_data_from``
     - The ``unpack`` key, ``codes_bufr_copy_data``
     - Decode the data section of a BUFR message or copy it into another
   * - ``eccodes::Library``
     - ``codes_get_api_version``, ``codes_context_set_*``
     - The library version, where it looks for definitions and samples,
       debug output
   * - ``eccodes::Logging``
     - ``codes_context_set_logging_proc``
     - Route the library's diagnostics through the ``log`` crate or a
       closure
   * - ``eccodes::Error``, ``Code``
     - The ``CODES_*`` return codes
     - The code the library returned plus the key or path the call was about

Quick Start
-----------

Add the crate:

.. code-block:: bash

   cargo add eccodes

:doc:`building` lists the requirements and the alternative of linking an
installed library.

This example builds a message from the library's GRIB2 sample, writes it to
a temporary file and reads the file back:

.. literalinclude:: ../../../rust/crates/eccodes/examples/quickstart.rs
   :language: rust
   :start-after: // [main]
   :end-before: // [end main]

.. toctree::
   :maxdepth: 2
   :caption: Contents
   :hidden:

   approach
   usage
   building

The per-item API reference is on docs.rs: `eccodes <https://docs.rs/eccodes>`_
and `eccodes-sys <https://docs.rs/eccodes-sys>`_.

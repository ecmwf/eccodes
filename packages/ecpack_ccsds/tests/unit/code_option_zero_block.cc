// SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <cassert>
#include <iostream>

#include <exception>
#include "ecpack/ccsds/detail/CodeOption.h"

using namespace ecpack::ccsds::detail;


int main()
{
    try {
        // Basic
        {
            ZeroBlockCodeOption co(1, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(2, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(3, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(4, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(5, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(6, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(7, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(8, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(9, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(10, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(11, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(12, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(13, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(14, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(15, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(16, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(17, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(18, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(19, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(20, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(21, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(22, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(23, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(24, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(25, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(26, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(27, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(28, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(29, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(30, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(31, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(32, CodeOptionSet::Basic);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }

        // Restricted
        {
            ZeroBlockCodeOption co(1, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 2);
        }
        {
            ZeroBlockCodeOption co(2, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 2);
        }
        {
            ZeroBlockCodeOption co(3, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 3);
        }
        {
            ZeroBlockCodeOption co(4, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 3);
        }
        {
            ZeroBlockCodeOption co(5, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(6, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(7, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(8, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 4);
        }
        {
            ZeroBlockCodeOption co(9, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(10, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(11, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(12, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(13, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(14, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(15, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(16, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 5);
        }
        {
            ZeroBlockCodeOption co(17, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(18, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(19, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(20, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(21, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(22, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(23, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(24, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(25, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(26, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(27, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(28, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(29, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(30, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(31, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
        {
            ZeroBlockCodeOption co(32, CodeOptionSet::Restricted);
            assert(co.value == 0x00);
            assert(co.length == 6);
        }
    }
    catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
    return 0;
}

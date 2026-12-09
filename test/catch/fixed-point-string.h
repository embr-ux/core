#pragma once

// Catch2 printing for embr::dsp::fixed_point, as "3.1875 (raw 51)"

#include <embr/dsp/v1/fp.h>

#include <catch2/catch_tostring.hpp>

#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

namespace Catch {

template <unsigned E, unsigned M, embr::dsp::fixed_point_options O, estd::endian En>
struct StringMaker<embr::dsp::fixed_point<E, M, O, En>>
{
    static std::string convert(const embr::dsp::fixed_point<E, M, O, En>& v)
    {
        // Widened so 8 bit raw values print as numbers, not chars
        const long long raw = v.value();
        std::ostringstream out;

        // Binary fractions are exact in a double, so this prints no noise
        out << std::setprecision(std::numeric_limits<double>::max_digits10)
            << double(raw) / double(1ULL << M) << " (raw " << raw << ')';

        return out.str();
    }
};

}

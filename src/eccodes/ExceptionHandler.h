/*
 * (C) Copyright 2025- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#pragma once

#include <grib_api_internal.h>
#include <tl/expected.hpp>
#include <atomic>
#include <tuple>
#include <type_traits>
#include <utility>

namespace eccodes
{

// Set when a definition file is found to be missing, and never cleared. Whatever the library computes
// from then on is not to be trusted, so no public function succeeds any more: each one gives
// GRIB_NO_DEFINITIONS, NULL, or 0 where it answers yes or no. The process goes on
inline std::atomic<bool> definitions_missing{ false };

// The same for the tools: a function, because a program does not share this variable with a library
// on every platform
bool definitions_are_missing();

// The number of public functions which this thread is inside of. Only the outermost one checks the
// flag: the calls which the library makes to itself are not interrupted, and run to their end
inline thread_local int api_depth = 0;

class ApiCall
{
public:
    ApiCall() :
        outermost_(api_depth++ == 0) {}
    ~ApiCall() { --api_depth; }
    bool outermost() const { return outermost_; }

private:
    const bool outermost_;
};

// Around a callback into code of the user: what it calls is outermost again, and checked
class UserCallback
{
public:
    UserCallback() :
        depth_(api_depth) { api_depth = 0; }
    ~UserCallback() { api_depth = depth_; }

private:
    const int depth_;
};

// A result which is not given to the caller is freed, if the caller would have owned it. Only called
// with a pointer which is not NULL: not every delete function accepts NULL.
// An index and a fieldset are not freed: they share open files with other objects. This is lost only
// for the calls which are in progress when the file is found missing: later ones stop at their start
template <typename T>
void discard_result(const T&)
{
}
inline void discard_result(grib_handle* h)
{
    grib_handle_delete(h);
}
inline void discard_result(grib_multi_handle* h)
{
    grib_multi_handle_delete(h);
}
inline void discard_result(grib_iterator* i)
{
    grib_iterator_delete(i);
}
inline void discard_result(grib_nearest* n)
{
    grib_nearest_delete(n);
}
inline void discard_result(grib_keys_iterator* i)
{
    grib_keys_iterator_delete(i);
}
inline void discard_result(bufr_keys_iterator* i)
{
    codes_bufr_keys_iterator_delete(i);
}

// A function which returns nothing cannot say that it failed. Only one which works on a message is
// not run, as it would write or change it. The others run: their outputs would be left unset
template <typename... Args>
inline constexpr bool takes_handle = std::disjunction_v<std::is_convertible<std::decay_t<Args>, const grib_handle*>...>;

// ExceptionHandler is a template class that handles exceptions thrown by a function.
// It catches specific exceptions and returns an expected value or an error status.
// With check, the function fails if a definition file is missing (see definitions_missing)
template <typename Func, typename... Args>
struct ExceptionHandler
{
    using ReturnType = decltype(std::declval<Func>()(std::declval<Args>()...));
    using ErrorType = int;

    static tl::expected<ReturnType, ErrorType> handle(bool check, Func&& f, Args&&... args)
    {
        const ApiCall call;
        check = check && call.outermost() && (!std::is_void_v<ReturnType> || takes_handle<Args...>);
        if (check && definitions_missing) {
            return tl::unexpected{ GRIB_NO_DEFINITIONS };
        }
        try {
            if constexpr (std::is_void_v<ReturnType>) {
                f(std::forward<Args>(args)...);
                if (check && definitions_missing) {
                    return tl::unexpected{ GRIB_NO_DEFINITIONS };
                }
                return tl::expected<void, ErrorType>{};
            }
            else {
                ReturnType result = f(std::forward<Args>(args)...);
                if (check && definitions_missing) {
                    if constexpr (std::is_pointer_v<ReturnType>) {
                        if (result) {
                            discard_result(result);
                        }
                    }
                    return tl::unexpected{ GRIB_NO_DEFINITIONS };
                }
                return result;
            }
        }
        catch (const std::exception& e) {
            const grib_context* c = grib_context_get_default();
            grib_context_log(c, GRIB_LOG_ERROR, "STL exception: %s", e.what());
            return tl::unexpected{ check && definitions_missing ? GRIB_NO_DEFINITIONS : GRIB_RUNTIME_ERROR };
        }
        catch (...) {
            const grib_context* c = grib_context_get_default();
            grib_context_log(c, GRIB_LOG_ERROR, "Unknown exception occurred.");
            return tl::unexpected{ check && definitions_missing ? GRIB_NO_DEFINITIONS : GRIB_RUNTIME_ERROR };
        }
    }
};

// Function to handle exceptions and return expected values
template <typename Func, typename... Args>
auto handleExceptions(Func&& f, Args&&... args)
{
    return ExceptionHandler<Func, Args...>::handle(true, std::forward<Func>(f), std::forward<Args>(args)...);
}

// For the functions which also work when a definition file is missing: those which delete or free,
// the context and its settings, the features
// For the functions which read the next message; their last argument is the error. They run also when
// a definition file is missing, so that the file advances and a loop over its messages ends: each
// message gives GRIB_NO_DEFINITIONS, the end of the file gives no error, as always
template <typename Func, typename... Args>
auto handleExceptionsReading(Func&& f, Args&&... args)
{
    const ApiCall call;
    auto result = ExceptionHandler<Func, Args...>::handle(false, std::forward<Func>(f), std::forward<Args>(args)...);
    const int* error = std::get<sizeof...(Args) - 1>(std::forward_as_tuple(args...));
    if (call.outermost() && definitions_missing && result) {
        if (*result)
            discard_result(*result);
        if (*result || (*error != GRIB_SUCCESS && *error != GRIB_END_OF_FILE))
            result = tl::unexpected{ GRIB_NO_DEFINITIONS };
    }
    return result;
}

template <typename Func, typename... Args>
auto handleExceptionsAlways(Func&& f, Args&&... args)
{
    return ExceptionHandler<Func, Args...>::handle(false, std::forward<Func>(f), std::forward<Args>(args)...);
}

// Helper functions to update error codes and return values
template <typename ErrorType>
int getErrorCode(tl::expected<ErrorType, ErrorType> result)
{
    if (result)
        return result.value();  // Error code originated from function return value
    else
        return result.error();  // Error code originated from exception handling
}

// For functions which answer yes or no, or give a count: with a missing definition file the answer
// is 0, as an error code would be read as yes
template <typename ErrorType>
int getCount(tl::expected<ErrorType, ErrorType> result)
{
    if (!result && result.error() == GRIB_NO_DEFINITIONS)
        return 0;
    return getErrorCode(result);
}

// Helper functions to update error codes and return values
// For functions that return error codes either as return value or through an output parameter
template <typename ValueType, typename ErrorType>
ValueType updateErrorAndReturnValue(tl::expected<ValueType, ErrorType> result, int* err)
{
    if (result) {
        return result.value();
    }
    else {
        // ECCODES_ASSERT(err != nullptr);
        *err = result.error();
        return {};
    }
}

template <typename ErrorType>
void updateErrorAndReturnValue(tl::expected<void, ErrorType> result, int* err)
{
    if (!result) {
        *err = result.error();
    }
}

// Helper functions to log errors and return values
// For function that do not return error codes
// A missing definition file has been logged where it was found. Nothing is logged here: a logging
// procedure which calls the library would be called again without end
template <typename ValueType, typename ErrorType>
ValueType logErrorAndReturnValue(tl::expected<ValueType, ErrorType> result)
{
    if (result) {
        return result.value();
    }
    else {
        if (result.error() != GRIB_NO_DEFINITIONS) {
            const grib_context* c = grib_context_get_default();
            grib_context_log(c, GRIB_LOG_ERROR, "%s", grib_get_error_message(result.error()));
        }
        return {};
    }
}

template <typename ErrorType>
void logErrorAndReturnValue(tl::expected<void, ErrorType> result)
{
    if (!result && result.error() != GRIB_NO_DEFINITIONS) {
        const grib_context* c = grib_context_get_default();
        grib_context_log(c, GRIB_LOG_ERROR, "%s", grib_get_error_message(result.error()));
    }
}

}  // namespace eccodes

/*
 * (C) Copyright 2026- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

// A request for memory which fails must give an error: not the end of the process, and not a success
// with a wrong result.
//
// Usage: codes_out_of_memory SCENARIO FILE [STEP [FIRST]]
//
// Does the work of the scenario (see scenario() below) while one request for memory fails: first number
// FIRST, then every STEP-th one after it. Each run is a process of its own. In each of them
//   - each call gives its usual result (error code and contents) or the error for this failure,
//   - the message can always be deleted,
//   - the same work with a new message then gives the usual results.
// If the failure is while the definitions are read, all later calls give GRIB_NO_DEFINITIONS.
// A run with an address sanitizer finds memory errors too, and shows where the request comes from.

#include "grib_api_internal.h"
#include "eccodes.h"

#ifdef ECCODES_ON_WINDOWS
int main()
{
    return 0;  // no fork
}
#else

    #include <cstdio>
    #include <cstdlib>
    #include <cstring>
    #include <functional>
    #include <string>
    #include <vector>

    #include <sys/wait.h>
    #include <unistd.h>

    #if defined(__has_feature)
        #if __has_feature(address_sanitizer)
            #define WITH_ADDRESS_SANITIZER
        #endif
    #endif
    #if defined(__SANITIZE_ADDRESS__) || defined(WITH_ADDRESS_SANITIZER)
        #include <sanitizer/common_interface_defs.h>
    #else
static void __sanitizer_print_stack_trace() {}
    #endif

static long requests = 0;     // number of requests for memory so far
static long fail_at = 0;      // the one which fails, 0: none
static bool verbose = false;  // show where the request which fails comes from

static bool refuse()
{
    if (++requests != fail_at) return false;
    if (verbose) {
        fprintf(stderr, "REFUSED %ld\n", requests);
        __sanitizer_print_stack_trace();
    }
    return true;
}
static void* test_malloc(const grib_context*, size_t size)
{
    return refuse() ? NULL : malloc(size);
}
static void* test_realloc(const grib_context*, void* p, size_t size)
{
    return refuse() ? NULL : realloc(p, size);
}
static void quiet(const grib_context*, int, const char*) {}

// ---------------------------------------------------------------------------------------------------------
// The calls. Each one gives its error code, and appends what it reads to a string

static ProductKind product = PRODUCT_GRIB;
static const char* path = NULL;
static codes_handle* h = NULL;
static codes_index* idx = NULL;

struct Call
{
    std::string name;
    std::function<int(std::string&)> run;
};
struct Result
{
    int err = 0;
    std::string contents;
    bool operator==(const Result& other) const { return err == other.err && contents == other.contents; }
};

template <typename T>
static void append(std::string& out, const T* values, size_t n)
{
    out.append(reinterpret_cast<const char*>(values), n * sizeof(T));
}

static Call open_message()
{
    return { "new handle", [](std::string&) {
                int err = 0;
                FILE* in = fopen(path, "rb");
                h = codes_handle_new_from_file(NULL, in, product, &err);
                fclose(in);
                return h ? 0 : err ? err
                                   : GRIB_END_OF_FILE;
            } };
}
static Call close_message()
{
    return { "delete handle", [](std::string&) {
                const int err = h ? codes_handle_delete(h) : 0;
                h = NULL;
                return err;
            } };
}
static Call set_long(const char* key, long value)
{
    return { std::string("set ") + key, [=](std::string&) { return codes_set_long(h, key, value); } };
}
static Call set_double(const char* key, double value)
{
    return { std::string("set ") + key, [=](std::string&) { return codes_set_double(h, key, value); } };
}
static Call set_string(const char* key, const char* value)
{
    return { std::string("set ") + key + "=" + value, [=](std::string&) {
                size_t len = strlen(value);
                return codes_set_string(h, key, value, &len);
            } };
}
static Call set_longs(const char* key, const std::vector<long>& values)
{
    return { std::string("set array ") + key, [=](std::string&) { return codes_set_long_array(h, key, values.data(), values.size()); } };
}
static Call set_doubles(const char* key, size_t n)
{
    return { std::string("set array ") + key, [=](std::string&) {
                std::vector<double> values(n);
                for (size_t i = 0; i < n; ++i)
                    values[i] = 200 + static_cast<double>(i % 97) / 4;
                return codes_set_double_array(h, key, values.data(), n);
            } };
}
static Call get_doubles(const char* key)
{
    return { std::string("get array ") + key, [=](std::string& out) {
                size_t n = 0;
                int err = codes_get_size(h, key, &n);
                if (err) return err;
                std::vector<double> values(n + 1);
                err = codes_get_double_array(h, key, values.data(), &n);
                if (!err) append(out, values.data(), n);
                return err;
            } };
}
static Call get_message()
{
    return { "get message", [](std::string& out) {
                const void* message = NULL;
                size_t size = 0;
                const int err = codes_get_message(h, &message, &size);
                if (!err) append(out, static_cast<const char*>(message), size);
                return err;
            } };
}
static Call clone()
{
    return { "clone", [](std::string&) {
                codes_handle* copy = codes_handle_clone(h);
                if (!copy) return GRIB_OUT_OF_MEMORY;
                const int err = codes_handle_delete(h);
                h = copy;
                return err;
            } };
}
// The value of a key, or its error, as text. An error for the failure is the error of the whole call
static int get_text(const char* name, std::string& out)
{
    char text[4096];
    size_t len = sizeof(text);
    const int err = codes_get_string(h, name, text, &len);
    out += std::string(name) + "=" + (err ? codes_get_error_message(err) : text) + "\n";
    return err == GRIB_OUT_OF_MEMORY || err == GRIB_NO_DEFINITIONS ? err : 0;
}
static Call all_keys(const char* name_space)
{
    return { std::string("all keys ") + (name_space ? name_space : ""), [=](std::string& out) {
                codes_keys_iterator* k = codes_keys_iterator_new(h, CODES_KEYS_ITERATOR_SKIP_DUPLICATES, name_space);
                if (!k) return GRIB_OUT_OF_MEMORY;
                int err = 0;
                while (codes_keys_iterator_next(k) == 1) {
                    const char* name = codes_keys_iterator_get_name(k);
                    const int e = name ? get_text(name, out) : GRIB_OUT_OF_MEMORY;
                    if (e) err = e;
                }
                const int e = codes_keys_iterator_delete(k);  // this tells if next() failed
                return e ? e : err;
            } };
}
static Call all_bufr_keys()
{
    return { "all BUFR keys", [](std::string& out) {
                codes_bufr_keys_iterator* k = codes_bufr_keys_iterator_new(h, 0);
                if (!k) return GRIB_OUT_OF_MEMORY;
                int err = 0;
                while (codes_bufr_keys_iterator_next(k) == 1) {
                    const char* name = codes_bufr_keys_iterator_get_name(k);
                    size_t n = 0;
                    int e = name ? codes_get_size(h, name, &n) : GRIB_OUT_OF_MEMORY;
                    if (!e) {
                        out += name;
                        std::vector<double> values(n + 1);
                        e = codes_get_double_array(h, name, values.data(), &n);
                        if (!e) append(out, values.data(), n);
                    }
                    if (e == GRIB_OUT_OF_MEMORY || e == GRIB_NO_DEFINITIONS) err = e;
                }
                const int e = codes_bufr_keys_iterator_delete(k);
                return e ? e : err;
            } };
}
static Call iterate()
{
    return { "geoiterator", [](std::string& out) {
                int err = 0;
                codes_iterator* it = codes_grib_iterator_new(h, 0, &err);
                if (!it) return err;
                double point[3];
                while (codes_grib_iterator_next(it, point, point + 1, point + 2) == 1)
                    append(out, point, 3);
                return codes_grib_iterator_delete(it);
            } };
}
static Call find_nearest()
{
    return { "nearest", [](std::string& out) {
                int err = 0;
                codes_nearest* n = codes_grib_nearest_new(h, &err);
                if (!n) return err;
                for (int i = 0; i < 3; ++i) {
                    double lats[4], lons[4], values[4], distances[4];
                    int indexes[4];
                    size_t len = 4;
                    const int e = codes_grib_nearest_find(n, h, 50 - 30 * i, 10 + 45 * i, i == 2 ? CODES_NEAREST_SAME_GRID : 0,
                                                          lats, lons, values, distances, indexes, &len);
                    if (e) {
                        if (err != GRIB_OUT_OF_MEMORY) err = e;  // others are usual, e.g. a point outside of the grid
                        continue;
                    }
                    append(out, lats, 4);
                    append(out, lons, 4);
                    append(out, values, 4);
                    append(out, distances, 4);
                    append(out, indexes, 4);
                }
                const int e = codes_grib_nearest_delete(n);
                return err ? err : e;
            } };
}
static Call read_fieldset()
{
    return { "fieldset", [](std::string& out) {
                int err = 0;
                const char* files[] = { path };
                const char* keys[] = { "level", "gridType" };
                codes_fieldset* set = codes_fieldset_new_from_files(NULL, files, 1, keys, 2, NULL, NULL, &err);
                if (!set) return err;
                while (codes_handle* f = codes_fieldset_next_handle(set, &err)) {
                    const void* message = NULL;
                    size_t size = 0;
                    if (!codes_get_message(f, &message, &size)) append(out, static_cast<const char*>(message), size);
                    codes_handle_delete(f);
                }
                codes_fieldset_delete(set);
                return err;
            } };
}
static Call copy_bufr_data()
{
    return { "copy BUFR data", [](std::string& out) {
                codes_handle* copy = codes_handle_clone(h);
                if (!copy) return GRIB_OUT_OF_MEMORY;
                int err = codes_set_long(copy, "unpack", 1);
                if (!err) err = codes_bufr_copy_data(h, copy);
                const void* message = NULL;
                size_t size = 0;
                if (!err) err = codes_get_message(copy, &message, &size);
                if (!err) append(out, static_cast<const char*>(message), size);
                const int e = codes_handle_delete(copy);
                return err ? err : e;
            } };
}
static std::vector<Call> index_calls()
{
    return { { "new index", [](std::string&) {
                  int err = 0;
                  idx = codes_index_new(NULL, "level,gridType", &err);
                  return idx ? 0 : err;
              } },
             { "index: add file", [](std::string&) { return codes_index_add_file(idx, path); } },
             { "index: read", [](std::string& out) {
                  size_t n = 0;
                  int err = codes_index_get_size(idx, "level", &n);
                  if (err) return err;
                  std::vector<long> levels(n);
                  if ((err = codes_index_get_long(idx, "level", levels.data(), &n))) return err;
                  append(out, levels.data(), n);
                  for (const long level : levels) {
                      if ((err = codes_index_select_long(idx, "level", level))) return err;
                      if ((err = codes_index_select_string(idx, "gridType", "regular_ll"))) return err;
                      while (codes_handle* f = codes_handle_new_from_index(idx, &err)) {
                          const void* message = NULL;
                          size_t size = 0;
                          if (!codes_get_message(f, &message, &size)) append(out, static_cast<const char*>(message), size);
                          codes_handle_delete(f);
                      }
                      if (err && err != GRIB_END_OF_INDEX) return err;
                  }
                  return 0;
              } },
             { "delete index", [](std::string&) {
                  if (idx) codes_index_delete(idx);
                  idx = NULL;
                  return 0;
              } },
             { "no index", [](std::string&) {
                  // As in a program which does not check that the index is there
                  size_t n = 0;
                  const int err = codes_index_get_size(idx, "level", &n);
                  if (err == CODES_NULL_INDEX) return 0;
                  return err ? err : CODES_INTERNAL_ERROR;
              } } };
}

static std::vector<Call> scenario(const std::string& name)
{
    if (name == "index") return index_calls();
    if (name == "fieldset") return { read_fieldset(), read_fieldset() };
    std::vector<Call> calls = { open_message() };
    const auto add = [&](const std::vector<Call>& more) { calls.insert(calls.end(), more.begin(), more.end()); };
    if (name == "read") add({ all_keys(NULL), get_doubles("values"), all_keys("mars"), all_keys("statistics"), clone(), get_message() });
    if (name == "geography") add({ iterate(), find_nearest(), get_message() });
    if (name == "packing") add({ set_doubles("values", 496), set_string("packingType", "grid_complex"), get_doubles("values"), set_string("packingType", "grid_second_order"), get_doubles("values"), set_long("bitmapPresent", 1), get_doubles("values"), get_message() });
    if (name == "step") add({ set_string("stepRange", "6-12"), set_string("stepType", "accum"), get_message(), set_string("stepType", "accum"), get_message(), all_keys("time") });
    if (name == "template") add({ set_long("forecastTime", 6), set_long("productDefinitionTemplateNumber", 1), get_message(), set_long("productDefinitionTemplateNumber", 1), set_long("perturbationNumber", 7), set_string("shortName", "2t"), get_message(), all_keys("ls") });
    if (name == "local") add({ set_long("setLocalDefinition", 1), set_long("localDefinitionNumber", 7), get_message(), set_string("type", "an"), get_message(), all_keys("mars") });
    if (name == "grid") add({ set_string("gridType", "rotated_ll"), set_long("tablesVersion", 20), get_message(), all_keys("geography") });
    if (name == "edition") add({ set_long("edition", 2), get_message(), set_long("edition", 2), get_message(), get_doubles("values"), all_keys("mars") });
    if (name == "bufr_read") add({ set_long("unpack", 1), all_bufr_keys(), get_doubles("numericValues"), copy_bufr_data(), get_message() });
    if (name == "bufr_write") {
        for (const long subsets : { 1, 300 }) {
            add({ set_long("numberOfSubsets", subsets), set_long("compressedData", subsets > 1),
                  set_longs("unexpandedDescriptors", { 301001, 301011, 12101 }), set_long("blockNumber", 3), set_double("airTemperature", 288.5),
                  set_doubles("airTemperature", subsets), set_long("pack", 1), get_message(), all_bufr_keys() });
        }
        add({ set_longs("inputDelayedDescriptorReplicationFactor", { 2, 3 }), set_long("numberOfSubsets", 2),
              set_longs("unexpandedDescriptors", { 301001, 101000, 31001, 12101 }), set_long("pack", 1), get_message(), clone(),
              set_long("unpack", 1), all_bufr_keys(), get_doubles("expandedDescriptors") });
    }
    calls.push_back(close_message());
    return calls;
}

// ---------------------------------------------------------------------------------------------------------

static std::vector<Result> work(const std::vector<Call>& calls)
{
    std::vector<Result> results;
    for (const Call& call : calls) {
        Result r;
        // Nothing can be done with a message or an index which was not created
        if (!h && !idx && !results.empty() && results.front().err && calls.back().name != "fieldset")
            r.err = results.front().err;
        else
            r.err = call.run(r.contents);
        results.push_back(r);
    }
    return results;
}

static bool is_error_for_failure(int err)
{
    return err == GRIB_OUT_OF_MEMORY || err == GRIB_NO_DEFINITIONS;
}

// One run in a process of its own. Returns 0 or the number of the reason why it fails
static int run(const std::vector<Call>& calls, const std::vector<Result>& usual, long n)
{
    requests = 0;
    fail_at = n;
    const std::vector<Result> now = work(calls);
    fail_at = 0;
    const std::vector<Result> again = work(calls);

    bool told = false, unusable = false;
    for (size_t i = 0; i < calls.size(); ++i) {
        const bool last = calls[i].name.compare(0, 6, "delete") == 0;  // the message or index is deleted
        if (is_error_for_failure(now[i].err) && !is_error_for_failure(usual[i].err)) {
            told = true;
            if (now[i].err == GRIB_NO_DEFINITIONS) unusable = true;
            if (!last || (now.front().err && !idx)) continue;
        }
        if (now[i] == usual[i]) continue;
        if (verbose) {
            fprintf(stderr, "WRONG: %s gives error %d and %zu bytes, usually error %d and %zu bytes\n", calls[i].name.c_str(),
                    now[i].err, now[i].contents.size(), usual[i].err, usual[i].contents.size());
        }
        return 1;
    }
    for (size_t i = 0; i < calls.size(); ++i) {
        if (again[i] == usual[i] || (unusable && again[i].err == GRIB_NO_DEFINITIONS)) continue;
        if (verbose) fprintf(stderr, "WRONG: with a new message, %s gives error %d, usually %d\n", calls[i].name.c_str(), again[i].err, usual[i].err);
        return 2;
    }
    return told ? 0 : 3;
}

static int run_apart(const std::vector<Call>& calls, const std::vector<Result>& usual, long n, bool show)
{
    fflush(NULL);
    const pid_t pid = fork();
    if (pid == 0) {
        alarm(300);
        verbose = show;
        const int why = run(calls, usual, n);
        if (show) fprintf(stderr, "END %ld: %d\n", n, why);
        fflush(NULL);
        _exit(why);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return status;
}

// The usual results, from a process of its own: this one must not load the definitions
static bool usual_results(const std::vector<Call>& calls, std::vector<Result>& results, long& total)
{
    FILE* file = tmpfile();
    if (!file) return false;
    fflush(NULL);
    const pid_t pid = fork();
    if (pid == 0) {
        requests = 0;
        for (const Result& r : work(calls)) {
            const size_t size = r.contents.size();
            fwrite(&r.err, sizeof(r.err), 1, file);
            fwrite(&size, sizeof(size), 1, file);
            fwrite(r.contents.data(), 1, size, file);
        }
        fwrite(&requests, sizeof(requests), 1, file);
        _exit(fclose(file) ? 1 : 0);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (status) return false;
    rewind(file);
    for (size_t i = 0; i < calls.size(); ++i) {
        Result r;
        size_t size = 0;
        if (fread(&r.err, sizeof(r.err), 1, file) != 1 || fread(&size, sizeof(size), 1, file) != 1) return false;
        r.contents.resize(size);
        if (fread(&r.contents[0], 1, size, file) != size) return false;
        if (r.err) printf("Usual error of %s: %s\n", calls[i].name.c_str(), codes_get_error_message(r.err));
        results.push_back(r);
    }
    const bool ok = fread(&total, sizeof(total), 1, file) == 1;
    fclose(file);
    return ok;
}

int main(int argc, char** argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s SCENARIO FILE [STEP [FIRST]]\n", argv[0]);
        return 2;
    }
    const std::vector<Call> calls = scenario(argv[1]);
    path = argv[2];
    const long step = argc > 3 ? atol(argv[3]) : 1;
    const long first = argc > 4 ? atol(argv[4]) : 1;
    if (strncmp(argv[1], "bufr", 4) == 0) product = PRODUCT_BUFR;
    if (step < 1 || first < 1) return 2;

    grib_context* c = codes_context_get_default();
    c->alloc_mem = test_malloc;
    c->realloc_mem = test_realloc;
    c->alloc_buffer_mem = test_malloc;
    c->realloc_buffer_mem = test_realloc;
    if (!getenv("CODES_OUT_OF_MEMORY_LOG")) codes_context_set_logging_proc(c, quiet);

    static const char* const reasons[] = { "", "a wrong result without the error", "a wrong result with a new message", "nobody is told" };
    long bad = 0, runs = 0;
    for (const bool loaded : { false, true }) {
        if (loaded) work(calls);
        std::vector<Result> usual;
        long total = 0;
        if (!usual_results(calls, usual, total)) {
            fprintf(stderr, "ERROR: the scenario does not work\n");
            return 2;
        }
        for (long n = first; n <= total; n += step) {
            ++runs;
            const int status = run_apart(calls, usual, n, false);
            if (status == 0) continue;
            const int code = WIFEXITED(status) ? WEXITSTATUS(status) : 0;
            if (++bad <= 20) {
                printf("FAIL: request %ld of %ld, definitions %s: %s %d %s\n", n, total, loaded ? "loaded" : "not loaded",
                       WIFSIGNALED(status) ? "signal" : "exit", WIFSIGNALED(status) ? WTERMSIG(status) : code, code < 4 ? reasons[code] : "");
            }
            run_apart(calls, usual, n, true);
        }
    }
    printf("%s %s: %ld runs, %ld failures\n", argv[1], argv[2], runs, bad);
    return bad ? 1 : 0;
}
#endif

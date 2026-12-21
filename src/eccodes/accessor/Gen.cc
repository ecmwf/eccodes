/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities
 * granted to it by virtue of its status as an intergovernmental organisation
 * nor does it submit to any jurisdiction.
 */

#include "Gen.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace eccodes::accessor
{

void Gen::init_accessor(const long len, grib_arguments* args)
{
    init(len, args);
}

void Gen::init(const long len, grib_arguments* /*param*/)
{
    grib_action* act = (grib_action*)(creator_);
    if (flags_ & GRIB_ACCESSOR_FLAG_TRANSIENT) {
        length_ = 0;
        if (!vvalue_)
            vvalue_ = (grib_virtual_value*)grib_context_malloc_clear(context_, sizeof(grib_virtual_value));
        vvalue_->type = get_native_type();
        vvalue_->length = len;
        if (act->default_value_ != NULL) {
            const char* p = 0;
            size_t s_len = 1;
            long l;
            int ret = 0;
            double d;
            char tmp[GRIB_STRING_LENGTH];
            grib_expression* expression = act->default_value_->get_expression(0);
            int type = expression->native_type(get_enclosing_handle());
            switch (type) {
                    // TODO(maee): add single-precision case

                case GRIB_TYPE_DOUBLE:
                    expression->evaluate_double(get_enclosing_handle(), &d);
                    pack_double(&d, &s_len);
                    break;

                case GRIB_TYPE_LONG:
                    expression->evaluate_long(get_enclosing_handle(), &l);
                    pack_long(&l, &s_len);
                    break;

                default:
                    s_len = sizeof(tmp);
                    p = expression->evaluate_string(get_enclosing_handle(), tmp, &s_len, &ret);
                    if (ret != GRIB_SUCCESS) {
                        grib_context_log(context_, GRIB_LOG_ERROR, "Unable to evaluate %s as string", name_);
                        ECCODES_ASSERT(0);
                    }
                    s_len = strlen(p) + 1;
                    pack_string(p, &s_len);
                    break;
            }
        }
    }
    else {
        length_ = len;
    }
}

void Gen::dump(eccodes::Dumper* dumper)
{
    const int type = get_native_type();
    switch (type) {
        case GRIB_TYPE_STRING:
            dumper->dump_string(this, NULL);
            break;
        case GRIB_TYPE_DOUBLE:
            dumper->dump_double(this, NULL);
            break;
        case GRIB_TYPE_LONG:
            dumper->dump_long(this, NULL);
            break;
        default:
            dumper->dump_bytes(this, NULL);
    }
}

long Gen::next_offset()
{
    return offset_ + length_;
}

int Gen::value_count(long* count)
{
    *count = 1;
    return 0;
}

size_t Gen::string_length()
{
    return GRIB_STRING_LENGTH;
}

long Gen::byte_count()
{
    return length_;
}

long Gen::get_native_type()
{
    grib_context_log(context_,
                     GRIB_LOG_ERROR,
                     "Accessor %s [%s] must implement 'get_native_type'",
                     name_,
                     accessor_type().c_str());
    return GRIB_TYPE_UNDEFINED;
}

bool Gen::accepts_native_type(long type)
{
    return type == get_native_type();
}

long Gen::byte_offset()
{
    return offset_;
}

// Subclasses can override byte_offset() and byte_count() and take them from keys
// of the message (e.g., section_pointer), so the range has to be checked before use
static bool is_inside_message(const grib_handle* h, long offset, long length)
{
    const size_t size = h->buffer->ulength;
    return offset >= 0 && length >= 0 &&
           (size_t)offset <= size && (size_t)length <= size - (size_t)offset;
}

int Gen::unpack_bytes(unsigned char* val, size_t* len)
{
    const unsigned char* buf = get_enclosing_handle()->buffer->data;
    const long length = byte_count();
    const long offset = byte_offset();

    if (!is_inside_message(get_enclosing_handle(), offset, length)) {
        grib_context_log(context_,
                         GRIB_LOG_ERROR,
                         "%s: %ld bytes at offset %ld are outside the message (%zu bytes)",
                         name_,
                         length,
                         offset,
                         get_enclosing_handle()->buffer->ulength);
        return GRIB_INVALID_MESSAGE;
    }

    if (*len < length) {
        grib_context_log(context_,
                         GRIB_LOG_ERROR,
                         "Wrong size for %s, it is %ld bytes long",
                         name_,
                         length);
        *len = length;
        return GRIB_ARRAY_TOO_SMALL;
    }

    memcpy(val, buf + offset, length);
    *len = length;

    return GRIB_SUCCESS;
}

int Gen::clear()
{
    unsigned char* buf = get_enclosing_handle()->buffer->data;
    const long length = byte_count();
    const long offset = byte_offset();

    if (!is_inside_message(get_enclosing_handle(), offset, length))
        return GRIB_INVALID_MESSAGE;

    memset(buf + offset, 0, length);

    return GRIB_SUCCESS;
}

int Gen::unpack_long(long* v, size_t* len)
{
    is_overridden_[UNPACK_LONG] = 0;
    int type = GRIB_TYPE_UNDEFINED;
    int err = 0;

    if (*len < 1)
        return GRIB_ARRAY_TOO_SMALL;

    // The longs of an accessor with an unpack_double only are its converted doubles: all of
    // them, as in unpack_float (an array key needs room for all its values)
    if (is_overridden_[UNPACK_DOUBLE] == 1) {
        // One value, the usual case, needs no allocation
        double one = 0.0;
        std::vector<double> many;
        double* d = &one;
        const size_t capacity = *len;
        if (capacity > 1) {
            many.resize(capacity);
            d = many.data();
        }
        size_t dlen = capacity;
        err = unpack_double(d, &dlen);
        if (is_overridden_[UNPACK_DOUBLE] == 1) {
            if (err) {
                if (err == GRIB_ARRAY_TOO_SMALL)
                    *len = dlen;
                return err;
            }
            const size_t n = std::min(dlen, capacity);
            for (size_t i = 0; i < n; ++i)
                v[i] = (d[i] == GRIB_MISSING_DOUBLE) ? GRIB_MISSING_LONG : (long)d[i];
            *len = n;
            grib_context_log(
                context_, GRIB_LOG_DEBUG, "Casting double %s to long", name_);
            return GRIB_SUCCESS;
        }
    }

    // A string is one value
    if (is_overridden_[UNPACK_STRING] == 1) {
        char val[GRIB_STRING_LENGTH];
        size_t l = sizeof(val);
        char* last = NULL;
        err = unpack_string(val, &l);

        if (is_overridden_[UNPACK_STRING] == 1) {
            if (err)
                return err;
            *v = strtol(val, &last, 10);

            if (*last == 0) {
                *len = 1;
                grib_context_log(
                    context_, GRIB_LOG_DEBUG, "Casting string %s to long", name_);
                return GRIB_SUCCESS;
            }
        }
    }

    grib_context_log(
        context_, GRIB_LOG_ERROR, "Cannot unpack key '%s' as long", name_);
    if (grib_get_native_type(get_enclosing_handle(), name_, &type) ==
        GRIB_SUCCESS) {
        grib_context_log(context_,
                         GRIB_LOG_ERROR,
                         "Hint: Try unpacking as %s",
                         grib_get_type_name(type));
    }
    return GRIB_NOT_IMPLEMENTED;
}

int Gen::unpack_double(double* v, size_t* len)
{
    return unpack_helper<double>(this, v, len);
}

// The floats of an accessor without its own unpack_float are the converted doubles of its
// unpack_double (accessors with a faster way override unpack_float)
int Gen::unpack_float(float* v, size_t* len)
{
    if (is_overridden_[UNPACK_DOUBLE]) {
        std::vector<double> d(*len);
        size_t dlen = *len;
        const int err = unpack_double(d.data(), &dlen);
        if (is_overridden_[UNPACK_DOUBLE]) {
            // The doubles of the unpack_double of the subclass
            if (err == GRIB_SUCCESS) {
                const size_t n = std::min(dlen, d.size());
                for (size_t i = 0; i < n; ++i)
                    v[i] = static_cast<float>(d[i]);
            }
            *len = dlen;
            return err;
        }
    }
    // No unpack_double: the cast of one long or string
    return unpack_helper<float>(this, v, len);
}

int Gen::unpack_float_as_double(float* v, size_t* len)
{
    std::vector<double> d(*len);
    size_t dlen = *len;
    const int err = unpack_double(d.data(), &dlen);
    if (err == GRIB_SUCCESS) {
        const size_t n = std::min(dlen, d.size());
        for (size_t i = 0; i < n; ++i)
            v[i] = static_cast<float>(d[i]);
    }
    *len = dlen;
    return err;
}

int Gen::unpack_string(char* v, size_t* len)
{
    is_overridden_[UNPACK_STRING] = 0;

    int err = 0;
    if (is_overridden_[UNPACK_DOUBLE] == 1) {
        double val = 0.0;
        size_t l = 1;
        err = unpack_double(&val, &l);
        if (is_overridden_[UNPACK_DOUBLE] == 1) {
            if (err)
                return err;
            char repres[64] = { 0 };
            snprintf(repres, sizeof(repres), "%g", val);
            const size_t size = strlen(repres) + 1;  // with the terminating NUL
            if (*len < size) {
                *len = size;
                return GRIB_BUFFER_TOO_SMALL;
            }
            memcpy(v, repres, size);
            *len = size - 1;
            grib_context_log(
                context_, GRIB_LOG_DEBUG, "Casting double %s to string", name_);
            return GRIB_SUCCESS;
        }
    }

    if (is_overridden_[UNPACK_LONG] == 1) {
        long val = 0;
        size_t l = 1;
        err = unpack_long(&val, &l);
        if (is_overridden_[UNPACK_LONG] == 1) {
            if (err)
                return err;
            char repres[64] = { 0 };
            snprintf(repres, sizeof(repres), "%ld", val);
            const size_t size = strlen(repres) + 1;  // with the terminating NUL
            if (*len < size) {
                *len = size;
                return GRIB_BUFFER_TOO_SMALL;
            }
            memcpy(v, repres, size);
            *len = size - 1;
            grib_context_log(
                context_, GRIB_LOG_DEBUG, "Casting long %s to string\n", name_);
            return GRIB_SUCCESS;
        }
    }

    return GRIB_NOT_IMPLEMENTED;
}

int Gen::unpack_string_array(char** v, size_t* len)
{
    size_t length = 0;

    if (*len < 1)
        return GRIB_ARRAY_TOO_SMALL;

    int err = grib_get_string_length_acc(this, &length);
    if (err)
        return err;
    v[0] = (char*)grib_context_malloc_clear(context_, length);
    unpack_string(v[0], &length);  // TODO(maee): check return value
    *len = 1;

    return GRIB_SUCCESS;
}

int Gen::pack_expression(grib_expression* e)
{
    size_t len = 1;
    long lval = 0;
    double dval = 0;
    const char* cval = NULL;
    int ret = 0;
    grib_handle* hand = get_enclosing_handle();

    // Use the native type of the expression not the accessor
    switch (e->native_type(hand)) {
        case GRIB_TYPE_LONG: {
            len = 1;
            ret = e->evaluate_long(hand, &lval);
            if (ret != GRIB_SUCCESS) {
                grib_context_log(context_, GRIB_LOG_ERROR, "Unable to set %s as long (from %s)",
                                 name_, e->class_name());
                return ret;
            }
            /*if (hand->context->debug)
                printf("ECCODES DEBUG Gen::pack_expression %s %ld\n", name,lval);*/
            return pack_long(&lval, &len);
        }

        case GRIB_TYPE_DOUBLE: {
            len = 1;
            ret = e->evaluate_double(hand, &dval);
            if (ret != GRIB_SUCCESS) {
                grib_context_log(context_, GRIB_LOG_ERROR, "Unable to set %s as double (from %s)",
                                 name_, e->class_name());
                return ret;
            }
            /*if (hand->context->debug)
                printf("ECCODES DEBUG Gen::pack_expression %s %g\n", name, dval);*/
            return pack_double(&dval, &len);
        }

        case GRIB_TYPE_STRING: {
            char tmp[GRIB_STRING_LENGTH_MAX];
            len = sizeof(tmp);
            cval = e->evaluate_string(hand, tmp, &len, &ret);
            if (ret != GRIB_SUCCESS) {
                grib_context_log(context_, GRIB_LOG_ERROR, "Unable to set %s as string (from %s)",
                                 name_, e->class_name());
                return ret;
            }
            len = strlen(cval);
            /*if (hand->context->debug)
                printf("ECCODES DEBUG Gen::pack_expression %s %s\n", name, cval);*/
            return pack_string(cval, &len);
        }
        default:
            break;
    }

    return GRIB_NOT_IMPLEMENTED;
}

int Gen::pack_long(const long* v, size_t* len)
{
    is_overridden_[PACK_LONG] = 0;
    grib_context* c = context_;
    if (is_overridden_[PACK_DOUBLE]) {
        double* val = (double*)grib_context_malloc(c, *len * (sizeof(double)));
        if (!val) {
            grib_context_log(c, GRIB_LOG_ERROR, "Unable to allocate %zu bytes", *len * (sizeof(double)));
            return GRIB_OUT_OF_MEMORY;
        }
        for (size_t i = 0; i < *len; i++)
            val[i] = v[i];
        int ret = pack_double(val, len);
        grib_context_free(c, val);
        if (is_overridden_[PACK_DOUBLE]) {
            return ret;
        }
    }

    grib_context_log(
        c, GRIB_LOG_ERROR, "Should not pack '%s' as an integer", name_);
    if (is_overridden_[PACK_STRING]) {
        grib_context_log(c, GRIB_LOG_ERROR, "Try packing as a string");
    }

    return GRIB_NOT_IMPLEMENTED;
}

int pack_double_array_as_long(grib_accessor* a, const double* v, size_t* len)
{
    grib_context* c = a->context_;
    int ret = GRIB_SUCCESS;
    size_t numBytes = *len * (sizeof(long));
    long* lValues = (long*)grib_context_malloc(c, numBytes);
    if (!lValues) {
        grib_context_log(
            c, GRIB_LOG_ERROR, "Unable to allocate %zu bytes", numBytes);
        return GRIB_OUT_OF_MEMORY;
    }
    for (size_t i = 0; i < *len; i++)
        lValues[i] = (long)v[i]; /* convert from double to long */
    ret = a->pack_long(lValues, len);
    grib_context_free(c, lValues);
    return ret;
}

int Gen::pack_double(const double* v, size_t* len)
{
    is_overridden_[PACK_DOUBLE] = 0;
    grib_context* c = context_;

    if (is_overridden_[PACK_LONG] || accessor_type() == "codetable") {
        /* ECC-648: Special case of codetable */
        return pack_double_array_as_long(this, v, len);
    }

    grib_context_log(
        c, GRIB_LOG_ERROR, "Should not pack '%s' as a double", name_);
    if (is_overridden_[PACK_STRING]) {
        grib_context_log(c, GRIB_LOG_ERROR, "Try packing as a string");
    }
    return GRIB_NOT_IMPLEMENTED;
}

int Gen::pack_string_array(const char** v, size_t* len)
{
    int err = 0;
    size_t length = 0;
    grib_accessor* as = 0;

    as = this;
    long i = (long)*len - 1;
    while (as && i >= 0) {
        length = strlen(v[i]);
        err = as->pack_string(v[i], &length);
        if (err)
            return err;
        --i;
        as = as->same_;
    }
    return GRIB_SUCCESS;
}

int Gen::pack_string(const char* v, size_t* /*len*/)
{
    is_overridden_[PACK_STRING] = 0;
    if (is_overridden_[PACK_DOUBLE]) {
        size_t l = 1;
        char* endPtr = NULL; /* for error handling */
        double val = strtod(v, &endPtr);
        if (*endPtr) {
            grib_context_log(context_,
                             GRIB_LOG_ERROR,
                             "%s: Invalid value (%s) for key '%s'. String cannot be "
                             "converted to a double",
                             __func__,
                             v,
                             name_);
            return GRIB_WRONG_TYPE;
        }
        return pack_double(&val, &l);
    }

    if (is_overridden_[PACK_LONG]) {
        size_t l = 1;
        long val = atol(v);
        int err = pack_long(&val, &l);
        if (is_overridden_[PACK_LONG]) {
            return err;
        }
    }

    grib_context_log(
        context_, GRIB_LOG_ERROR, "Should not pack '%s' as string", name_);
    return GRIB_NOT_IMPLEMENTED;
}

int Gen::pack_bytes(const unsigned char* val, size_t* len)
{
    const size_t length = *len;
    if (length_ != length) {
        grib_context_log(
            context_,
            GRIB_LOG_ERROR,
            "pack_bytes: Wrong size (%zu) for %s. It is %ld bytes long",
            length,
            name_,
            length_);
        return GRIB_BUFFER_TOO_SMALL;
    }
    grib_buffer_replace(this, val, length, 1, 1);
    return GRIB_SUCCESS;
}

void Gen::destroy(grib_context* ct)
{
    grib_dependency_remove_observed(this);
    grib_dependency_remove_observer(this);
    if (vvalue_ != NULL) {
        grib_context_free(ct, vvalue_);
        vvalue_ = NULL;
    }
    /*grib_context_log(ct,GRIB_LOG_DEBUG,"address=%p",a);*/
}

grib_section* Gen::sub_section()
{
    return NULL;
}

int Gen::notify_change(grib_accessor* observed)
{
    /* Default behaviour is to notify creator */
    return creator_->notify_change(this, observed);
}

void Gen::update_size(size_t /*s*/)
{
    grib_context_log(context_,
                     GRIB_LOG_FATAL,
                     "Accessor %s [%s] must implement 'update_size'",
                     name_,
                     accessor_type().c_str());
}

grib_accessor* Gen::next_accessor()
{
    return next(this, 1);
}

grib_accessor* Gen::next(grib_accessor* a, int /*mod*/)
{
    grib_accessor* next = NULL;
    if (a->next_) {
        next = a->next_;
    }
    else {
        if (a->parent_->owner)
            next = a->parent_->owner->next(a->parent_->owner, 0);
    }
    return next;
}

int Gen::compare(grib_accessor* /*b*/)
{
    return GRIB_NOT_IMPLEMENTED;
}

/* Redefined in all padding */

size_t Gen::preferred_size(int /*from_handle*/)
{
    return length_;
}

int Gen::is_missing_internal()
{
    return is_missing();
}

int Gen::is_missing()
{
    int i = 0;
    int is_missing = 1;
    unsigned char ones = 0xff;
    unsigned char* v = NULL;

    if (flags_ & GRIB_ACCESSOR_FLAG_TRANSIENT) {
        if (vvalue_ == NULL) {
            grib_context_log(context_,
                             GRIB_LOG_ERROR,
                             "%s internal error (flags=0x%lX)",
                             name_,
                             flags_);
            ECCODES_ASSERT(!"Gen::is_missing(): vvalue == NULL");
            return 0;
        }
        return vvalue_->missing;
    }
    ECCODES_ASSERT(length_ >= 0);

    v = get_enclosing_handle()->buffer->data + offset_;

    for (i = 0; i < length_; i++) {
        if (*v != ones) {
            is_missing = 0;
            break;
        }
        v++;
    }

    return is_missing;
}

int Gen::unpack_double_element(size_t /*i*/, double* /*val*/)
{
    return GRIB_NOT_IMPLEMENTED;
}

int Gen::unpack_double_element_set(const size_t* /*index_array*/,
                                   size_t /*len*/,
                                   double* /*val_array*/)
{
    return GRIB_NOT_IMPLEMENTED;
}

int Gen::unpack_double_subarray(double* /*val*/,
                                size_t /*start*/,
                                size_t /*len*/)
{
    return GRIB_NOT_IMPLEMENTED;
}

grib_accessor* Gen::clone(grib_section* s, int* err)
{
    grib_context* ct = context_;
    grib_context_log(ct, GRIB_LOG_DEBUG, "clone %s ==> %s", accessor_type().c_str(), name_);
    return make_clone(s, err);
}

grib_accessor* Gen::make_clone(grib_section* /*s*/, int* err)
{
    *err = GRIB_NOT_IMPLEMENTED;
    return NULL;
}

long Gen::get_next_position_offset()
{
    return next_offset();
}

Gen::~Gen() {}

void Gen::post_init()
{
    return;
}
int Gen::pack_missing()
{
    throw std::runtime_error("Gen::pack_missing not implemented");
}
// Floats are packed as the converted doubles: the result of pack_double with (double)v[i] (accessors
// with a faster way override pack_float and must give the same result)
int Gen::pack_float(const float* v, size_t* len)
{
    return pack_float_as_double(v, len);
}

int Gen::pack_float_as_double(const float* v, size_t* len)
{
    const std::vector<double> d(v, v + *len);
    return pack_double(d.data(), len);
}
void Gen::resize(size_t)
{
    throw std::runtime_error("Gen::resize not implemented");
}
int Gen::nearest_smaller_value(double, double*)
{
    throw std::runtime_error(
        "Gen::nearest_smaller_value not implemented");
}
int Gen::unpack_float_element(size_t, float*)
{
    throw std::runtime_error(
        "Gen::unpack_float_element not implemented");
}
int unpack_element_set(const size_t*, size_t, double*)
{
    throw std::runtime_error(
        "Gen::unpack_element_set not implemented");
}
int Gen::unpack_float_element_set(const size_t*,
                                  size_t,
                                  float*)
{
    throw std::runtime_error(
        "Gen::unpack_float_element_set not implemented");
}

}  // namespace eccodes::accessor

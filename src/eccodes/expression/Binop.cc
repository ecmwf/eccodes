/*
 * (C) Copyright 2005- ECMWF.
 *
 * This software is licensed under the terms of the Apache Licence Version 2.0
 * which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
 *
 * In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
 * virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
 */

#include "Binop.h"
#include <climits>
#include <cmath>

namespace eccodes::expression
{

// Integer division and modulo raise SIGFPE if the divisor is zero (also for LONG_MIN / -1).
// A product which wraps could pass later range checks.
// The operands can come from the message being decoded so must be checked before the operator is called
static int check_integer_division(const grib_context* c, const Expression::BinopLongProc& func, long a, long b)
{
    const grib_binop_long_proc* proc = func.target<grib_binop_long_proc>();
    if (proc && (*proc == &grib_op_div || *proc == &grib_op_modulo)) {
        if (b == 0) {
            grib_context_log(c, GRIB_LOG_ERROR, "Binop: Division by zero");
            return GRIB_INVALID_ARGUMENT;
        }
        if (a == LONG_MIN && b == -1) {
            grib_context_log(c, GRIB_LOG_ERROR, "Binop: Integer overflow in division");
            return GRIB_INVALID_ARGUMENT;
        }
    }
    if (proc && *proc == &grib_op_mul && std::fabs((double)a * (double)b) >= -(double)LONG_MIN) {
        grib_context_log(c, GRIB_LOG_ERROR, "Binop: Integer overflow in multiplication");
        return GRIB_OUT_OF_RANGE;
    }
    return GRIB_SUCCESS;
}

// See ECC-2192: Better error message when comparing strings
void Binop::print_error(grib_handle* h) const
{
    const int ltype = left_->native_type(h);
    const int rtype = right_->native_type(h);
    if (ltype == GRIB_TYPE_STRING && rtype == GRIB_TYPE_STRING) {
        grib_context_log(h->context, GRIB_LOG_ERROR, "Cannot process string arguments");
        grib_context_log(h->context, GRIB_LOG_ERROR, "Hint: To compare strings, use the 'is' or 'isnot' operators");

        // if (long_func_ && long_func_.target<std::equal_to<long>>()) {
        //     grib_context_log(h->context, GRIB_LOG_ERROR, "Hint: To compare strings use the 'is' operator");
        // }
        // if (long_func_ && long_func_.target<std::not_equal_to<long>>()) {
        //     grib_context_log(h->context, GRIB_LOG_ERROR, "Hint: To compare strings use the 'isnot' operator");
        // }
    }
}

int Binop::evaluate_long(grib_handle* h, long* lres) const
{
    long v1 = 0;
    long v2 = 0;

    // int typeLeft, typeRight;
    // const char* nameLeft;
    // const char* nameRight;
    // typeLeft = grib_expression_native_type(h, left_);
    // typeRight = grib_expression_native_type(h, right_);
    // nameLeft = grib_expression_get_name(left_);
    // nameRight= grib_expression_get_name(right_);
    // printf("eval_long nameLeft=%s (type=%d), nameRight=%s (type=%d)\n",nameLeft,typeLeft, nameRight,typeRight);
    // grib_expression_print(h->context, g, h);
    // printf("\n");

    int ret = left_->evaluate_long(h, &v1);
    if (ret != GRIB_SUCCESS) {
        print_error(h);
        return ret;
    }

    ret = right_->evaluate_long(h, &v2);
    if (ret != GRIB_SUCCESS) {
        print_error(h);
        return ret;
    }

    ret = check_integer_division(h->context, long_func_, v1, v2);
    if (ret != GRIB_SUCCESS)
        return ret;

    *lres = long_func_(v1, v2);
    return GRIB_SUCCESS;
}

int Binop::evaluate_double(grib_handle* h, double* dres) const
{
    double v1 = 0.0;
    double v2 = 0.0;

    //     {
    //         int typeLeft, typeRight;
    //         const char* nameLeft;
    //         const char* nameRight;
    //         typeLeft = grib_expression_native_type(h, left_);
    //         typeRight = grib_expression_native_type(h, right_);
    //         nameLeft = grib_expression_get_name(left_);
    //         nameRight= grib_expression_get_name(right_);
    //         printf("eval_dbl nameLeft=%s (type=%d), nameRight=%s (type=%d)\n",nameLeft,typeLeft, nameRight,typeRight);
    //         grib_expression_print(h->context, g, h);
    //         printf("\n");
    //     }

    int ret = left_->evaluate_double(h, &v1);
    if (ret != GRIB_SUCCESS)
        return ret;

    ret = right_->evaluate_double(h, &v2);
    if (ret != GRIB_SUCCESS)
        return ret;

    if (!double_func_) {
        // No double version of the operator (e.g., modulo): the operands are converted to long
        ret = check_integer_division(h->context, long_func_, v1, v2);
        if (ret != GRIB_SUCCESS)
            return ret;
    }

    *dres = double_func_ ? double_func_(v1, v2) : long_func_(v1, v2);

    return GRIB_SUCCESS;
}

void Binop::print(grib_context* c, grib_handle* f, FILE* out) const
{
    // Cover a subset of the most commonly used functions
    // TODO(maee): Can be done in a much better way!
    //             e.g., the yacc parser passing in the functions name
    if (long_func_ && long_func_.target<std::equal_to<long>>()) {
        fprintf(out, "equals(");
    }
    else if (long_func_ && long_func_.target<std::not_equal_to<long>>()) {
        fprintf(out, "not_equals(");
    }
    else if (long_func_ && long_func_.target<std::less<long>>()) {
        fprintf(out, "less_than(");
    }
    else if (long_func_ && long_func_.target<std::greater<long>>()) {
        fprintf(out, "greater_than(");
    }
    else {
        fprintf(out, "binop(");
    }
    left_->print(c, f, out);
    fprintf(out, ",");
    right_->print(c, f, out);
    fprintf(out, ")");
}

void Binop::destroy(grib_context* c)
{
    left_->destroy(c);
    delete left_;
    right_->destroy(c);
    delete right_;
}

void Binop::add_dependency(grib_accessor* observer)
{
    left_->add_dependency(observer);
    right_->add_dependency(observer);
}

Binop::Binop(BinopLongProc long_func,
             BinopDoubleProc double_func,
             Expression* left, Expression* right)
{
    left_ = left;
    right_ = right;
    long_func_ = long_func;
    double_func_ = double_func;
}

int Binop::native_type(grib_handle* h) const
{
    /* See GRIB-394 : The type of this binary expression will be double if any of its operands are double */
    if (left_->native_type(h) == GRIB_TYPE_DOUBLE ||
        right_->native_type(h) == GRIB_TYPE_DOUBLE) {
        return GRIB_TYPE_DOUBLE;
    }
    return long_func_ ? GRIB_TYPE_LONG : GRIB_TYPE_DOUBLE;
}

}  // namespace eccodes::expression


grib_expression* new_binop_expression(grib_binop_long_proc long_func, grib_binop_double_proc double_func, grib_expression* left, grib_expression* right)
{
    return new eccodes::expression::Binop(long_func, double_func, left, right);
}

// grib_expression* new_binop_expression(grib_context* c,
//                                       eccodes::Expression::BinopLongProc long_func,
//                                       eccodes::Expression::BinopDoubleProc double_func,
//                                       grib_expression* left, grib_expression* right)
//{
//     return new eccodes::expression::Binop(c, long_func, double_func, left, right);
// }

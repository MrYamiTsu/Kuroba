#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

#include "../include/stdlib_krb.h"
#include "../include/memory.h"
#include "../include/object.h"
#include "../include/vm.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static ObjClass *clsVec2 = NULL;
static ObjClass *clsVec3 = NULL;
static ObjClass *clsMat2 = NULL;
static ObjClass *clsMat3 = NULL;
static ObjClass *clsMat4 = NULL;
static ObjClass *clsComplex = NULL;

static double as_num(KrbValue v, bool *ok)
{
    if (v.type == VAL_INT) { if (ok) *ok = true; return (double)v.as.integer; }
    if (v.type == VAL_FLOAT) { if (ok) *ok = true; return v.as.number; }
    if (ok) *ok = false;
    return 0.0;
}

static void tbl_set_fn(ObjTable *tbl, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&tbl->fields, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static void cls_set_fn(ObjClass *kl, const char *name, NativeFn fn)
{
    ObjNative *nat = krb_new_native(fn, name);
    krb_table_set(&kl->methods, name, (int)strlen(name), krb_obj_val((Obj *)nat), false);
}

static double inst_get_num(ObjInstance *inst, const char *field)
{
    KrbValue v;
    if (krb_table_get(&inst->fields, field, (int)strlen(field), &v))
        return as_num(v, NULL);
    return 0.0;
}

static bool is_inst_of(KrbValue v, ObjClass *kl)
{
    return IS_INSTANCE(v) && AS_INSTANCE(v)->klass == kl;
}

/* ============================================================================
 * Extra Scalar Math Functions on Std.Math
 * ============================================================================ */

static KrbValue m_tan(int n, KrbValue *a)   { return krb_float(n >= 1 ? tan(as_num(a[0], NULL)) : 0.0); }
static KrbValue m_asin(int n, KrbValue *a)  { return krb_float(n >= 1 ? asin(as_num(a[0], NULL)) : 0.0); }
static KrbValue m_acos(int n, KrbValue *a)  { return krb_float(n >= 1 ? acos(as_num(a[0], NULL)) : 0.0); }
static KrbValue m_atan(int n, KrbValue *a)  { return krb_float(n >= 1 ? atan(as_num(a[0], NULL)) : 0.0); }
static KrbValue m_atan2(int n, KrbValue *a) { return krb_float(n >= 2 ? atan2(as_num(a[0], NULL), as_num(a[1], NULL)) : 0.0); }
static KrbValue m_log(int n, KrbValue *a)   { return krb_float(n >= 1 ? log(as_num(a[0], NULL)) : 0.0); }
static KrbValue m_log10(int n, KrbValue *a) { return krb_float(n >= 1 ? log10(as_num(a[0], NULL)) : 0.0); }
static KrbValue m_exp(int n, KrbValue *a)   { return krb_float(n >= 1 ? exp(as_num(a[0], NULL)) : 1.0); }
static KrbValue m_deg(int n, KrbValue *a)   { return krb_float(n >= 1 ? as_num(a[0], NULL) * (180.0 / M_PI) : 0.0); }
static KrbValue m_rad(int n, KrbValue *a)   { return krb_float(n >= 1 ? as_num(a[0], NULL) * (M_PI / 180.0) : 0.0); }

/* ============================================================================
 * Vec2 & Vec3
 * ============================================================================ */

static KrbValue make_vec2(double x, double y)
{
    ObjInstance *inst = krb_new_instance(clsVec2);
    krb_table_set(&inst->fields, "x", 1, krb_float(x), false);
    krb_table_set(&inst->fields, "y", 1, krb_float(y), false);
    return krb_obj_val((Obj *)inst);
}

static KrbValue make_vec3(double x, double y, double z)
{
    ObjInstance *inst = krb_new_instance(clsVec3);
    krb_table_set(&inst->fields, "x", 1, krb_float(x), false);
    krb_table_set(&inst->fields, "y", 1, krb_float(y), false);
    krb_table_set(&inst->fields, "z", 1, krb_float(z), false);
    return krb_obj_val((Obj *)inst);
}

static KrbValue vec2_init(int n, KrbValue *a)
{
    ObjInstance *self = AS_INSTANCE(a[-1]);
    double x = (n >= 1) ? as_num(a[0], NULL) : 0.0;
    double y = (n >= 2) ? as_num(a[1], NULL) : 0.0;
    krb_table_set(&self->fields, "x", 1, krb_float(x), false);
    krb_table_set(&self->fields, "y", 1, krb_float(y), false);
    return a[-1];
}

static KrbValue vec2_add(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    if (n < 1 || !is_inst_of(a[0], clsVec2)) { krb_raise_error("TypeError", "Vec2 + expects a Vec2."); return krb_null(); }
    ObjInstance *o = AS_INSTANCE(a[0]);
    return make_vec2(inst_get_num(s, "x") + inst_get_num(o, "x"), inst_get_num(s, "y") + inst_get_num(o, "y"));
}

static KrbValue vec2_sub(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    if (n < 1 || !is_inst_of(a[0], clsVec2)) { krb_raise_error("TypeError", "Vec2 - expects a Vec2."); return krb_null(); }
    ObjInstance *o = AS_INSTANCE(a[0]);
    return make_vec2(inst_get_num(s, "x") - inst_get_num(o, "x"), inst_get_num(s, "y") - inst_get_num(o, "y"));
}

static KrbValue vec2_mul(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double sx = inst_get_num(s, "x"), sy = inst_get_num(s, "y");
    bool isNum = false;
    double k = (n >= 1) ? as_num(a[0], &isNum) : 0.0;
    if (isNum) return make_vec2(sx * k, sy * k);
    if (n >= 1 && is_inst_of(a[0], clsVec2))
    {
        ObjInstance *o = AS_INSTANCE(a[0]);
        return make_vec2(sx * inst_get_num(o, "x"), sy * inst_get_num(o, "y"));
    }
    krb_raise_error("TypeError", "Vec2 * expects a number or Vec2.");
    return krb_null();
}

static KrbValue vec2_div(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    bool isNum = false;
    double k = (n >= 1) ? as_num(a[0], &isNum) : 0.0;
    if (!isNum || k == 0.0) { krb_raise_error("MathError", "Vec2 division by zero or non-number."); return krb_null(); }
    return make_vec2(inst_get_num(s, "x") / k, inst_get_num(s, "y") / k);
}

static KrbValue vec2_eq(int n, KrbValue *a)
{
    if (n < 1 || !is_inst_of(a[0], clsVec2)) return krb_bool(false);
    ObjInstance *s = AS_INSTANCE(a[-1]), *o = AS_INSTANCE(a[0]);
    return krb_bool(fabs(inst_get_num(s, "x") - inst_get_num(o, "x")) < 1e-9 &&
                    fabs(inst_get_num(s, "y") - inst_get_num(o, "y")) < 1e-9);
}

static KrbValue vec2_str(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    char buf[96];
    snprintf(buf, sizeof(buf), "Vec2(%g, %g)", inst_get_num(s, "x"), inst_get_num(s, "y"));
    return krb_heap_string_copy(buf, strlen(buf));
}

static KrbValue vec2_mag(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double x = inst_get_num(s, "x"), y = inst_get_num(s, "y");
    return krb_float(sqrt(x * x + y * y));
}

static KrbValue vec2_norm(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double x = inst_get_num(s, "x"), y = inst_get_num(s, "y");
    double m = sqrt(x * x + y * y);
    return (m > 1e-12) ? make_vec2(x / m, y / m) : make_vec2(0.0, 0.0);
}

static KrbValue vec2_dot_m(int n, KrbValue *a)
{
    if (n < 1 || !is_inst_of(a[0], clsVec2)) { krb_raise_error("TypeError", "Vec2.dot expects a Vec2."); return krb_null(); }
    ObjInstance *s = AS_INSTANCE(a[-1]), *o = AS_INSTANCE(a[0]);
    return krb_float(inst_get_num(s, "x") * inst_get_num(o, "x") + inst_get_num(s, "y") * inst_get_num(o, "y"));
}

static KrbValue vec3_init(int n, KrbValue *a)
{
    ObjInstance *self = AS_INSTANCE(a[-1]);
    double x = (n >= 1) ? as_num(a[0], NULL) : 0.0;
    double y = (n >= 2) ? as_num(a[1], NULL) : 0.0;
    double z = (n >= 3) ? as_num(a[2], NULL) : 0.0;
    krb_table_set(&self->fields, "x", 1, krb_float(x), false);
    krb_table_set(&self->fields, "y", 1, krb_float(y), false);
    krb_table_set(&self->fields, "z", 1, krb_float(z), false);
    return a[-1];
}

static KrbValue vec3_add(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    if (n < 1 || !is_inst_of(a[0], clsVec3)) { krb_raise_error("TypeError", "Vec3 + expects a Vec3."); return krb_null(); }
    ObjInstance *o = AS_INSTANCE(a[0]);
    return make_vec3(inst_get_num(s, "x") + inst_get_num(o, "x"),
                     inst_get_num(s, "y") + inst_get_num(o, "y"),
                     inst_get_num(s, "z") + inst_get_num(o, "z"));
}

static KrbValue vec3_sub(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    if (n < 1 || !is_inst_of(a[0], clsVec3)) { krb_raise_error("TypeError", "Vec3 - expects a Vec3."); return krb_null(); }
    ObjInstance *o = AS_INSTANCE(a[0]);
    return make_vec3(inst_get_num(s, "x") - inst_get_num(o, "x"),
                     inst_get_num(s, "y") - inst_get_num(o, "y"),
                     inst_get_num(s, "z") - inst_get_num(o, "z"));
}

static KrbValue vec3_mul(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double sx = inst_get_num(s, "x"), sy = inst_get_num(s, "y"), sz = inst_get_num(s, "z");
    bool isNum = false;
    double k = (n >= 1) ? as_num(a[0], &isNum) : 0.0;
    if (isNum) return make_vec3(sx * k, sy * k, sz * k);
    if (n >= 1 && is_inst_of(a[0], clsVec3))
    {
        ObjInstance *o = AS_INSTANCE(a[0]);
        return make_vec3(sx * inst_get_num(o, "x"), sy * inst_get_num(o, "y"), sz * inst_get_num(o, "z"));
    }
    krb_raise_error("TypeError", "Vec3 * expects a number or Vec3.");
    return krb_null();
}

static KrbValue vec3_div(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    bool isNum = false;
    double k = (n >= 1) ? as_num(a[0], &isNum) : 0.0;
    if (!isNum || k == 0.0) { krb_raise_error("MathError", "Vec3 division by zero or non-number."); return krb_null(); }
    return make_vec3(inst_get_num(s, "x") / k, inst_get_num(s, "y") / k, inst_get_num(s, "z") / k);
}

static KrbValue vec3_eq(int n, KrbValue *a)
{
    if (n < 1 || !is_inst_of(a[0], clsVec3)) return krb_bool(false);
    ObjInstance *s = AS_INSTANCE(a[-1]), *o = AS_INSTANCE(a[0]);
    return krb_bool(fabs(inst_get_num(s, "x") - inst_get_num(o, "x")) < 1e-9 &&
                    fabs(inst_get_num(s, "y") - inst_get_num(o, "y")) < 1e-9 &&
                    fabs(inst_get_num(s, "z") - inst_get_num(o, "z")) < 1e-9);
}

static KrbValue vec3_str(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    char buf[128];
    snprintf(buf, sizeof(buf), "Vec3(%g, %g, %g)", inst_get_num(s, "x"), inst_get_num(s, "y"), inst_get_num(s, "z"));
    return krb_heap_string_copy(buf, strlen(buf));
}

static KrbValue vec3_mag(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double x = inst_get_num(s, "x"), y = inst_get_num(s, "y"), z = inst_get_num(s, "z");
    return krb_float(sqrt(x * x + y * y + z * z));
}

static KrbValue vec3_norm(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double x = inst_get_num(s, "x"), y = inst_get_num(s, "y"), z = inst_get_num(s, "z");
    double m = sqrt(x * x + y * y + z * z);
    return (m > 1e-12) ? make_vec3(x / m, y / m, z / m) : make_vec3(0.0, 0.0, 0.0);
}

static KrbValue vec3_dot_m(int n, KrbValue *a)
{
    if (n < 1 || !is_inst_of(a[0], clsVec3)) { krb_raise_error("TypeError", "Vec3.dot expects a Vec3."); return krb_null(); }
    ObjInstance *s = AS_INSTANCE(a[-1]), *o = AS_INSTANCE(a[0]);
    return krb_float(inst_get_num(s, "x") * inst_get_num(o, "x") +
                     inst_get_num(s, "y") * inst_get_num(o, "y") +
                     inst_get_num(s, "z") * inst_get_num(o, "z"));
}

static KrbValue vec3_cross_m(int n, KrbValue *a)
{
    if (n < 1 || !is_inst_of(a[0], clsVec3)) { krb_raise_error("TypeError", "Vec3.cross expects a Vec3."); return krb_null(); }
    ObjInstance *s = AS_INSTANCE(a[-1]), *o = AS_INSTANCE(a[0]);
    double ax = inst_get_num(s, "x"), ay = inst_get_num(s, "y"), az = inst_get_num(s, "z");
    double bx = inst_get_num(o, "x"), by = inst_get_num(o, "y"), bz = inst_get_num(o, "z");
    return make_vec3(ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx);
}

/* ============================================================================
 * Matrices (Mat2, Mat3, Mat4) — flat row-major ObjList in inst->fields["m"]
 * ============================================================================ */

static int mat_dim(ObjClass *kl)
{
    if (kl == clsMat2) return 2;
    if (kl == clsMat3) return 3;
    if (kl == clsMat4) return 4;
    return 0;
}

static ObjClass *mat_class_for_dim(int d)
{
    if (d == 2) return clsMat2;
    if (d == 3) return clsMat3;
    return clsMat4;
}

static KrbValue make_mat(int d, const double *vals)
{
    ObjInstance *inst = krb_new_instance(mat_class_for_dim(d));
    ObjList *list = krb_new_list();
    int total = d * d;
    for (int i = 0; i < total; i++)
        krb_write_value_array(&list->elements, krb_float(vals[i]));
    krb_table_set(&inst->fields, "m", 1, krb_obj_val((Obj *)list), false);
    return krb_obj_val((Obj *)inst);
}

static bool mat_read(ObjInstance *inst, int d, double *out)
{
    KrbValue mv;
    if (!krb_table_get(&inst->fields, "m", 1, &mv) || !IS_LIST(mv))
        return false;
    ObjList *l = AS_LIST(mv);
    int total = d * d;
    for (int i = 0; i < total; i++)
        out[i] = (i < l->elements.count) ? as_num(l->elements.values[i], NULL) : 0.0;
    return true;
}

static KrbValue mat_init_common(int d, int n, KrbValue *a)
{
    ObjInstance *self = AS_INSTANCE(a[-1]);
    double vals[16];
    int total = d * d;
    if (n == 1 && IS_LIST(a[0]))
    {
        ObjList *l = AS_LIST(a[0]);
        for (int i = 0; i < total; i++)
            vals[i] = (i < l->elements.count) ? as_num(l->elements.values[i], NULL) : 0.0;
    }
    else if (n >= total)
    {
        for (int i = 0; i < total; i++)
            vals[i] = as_num(a[i], NULL);
    }
    else
    {
        /* Default: identity matrix */
        memset(vals, 0, sizeof(vals));
        for (int i = 0; i < d; i++)
            vals[i * d + i] = 1.0;
    }
    ObjList *list = krb_new_list();
    for (int i = 0; i < total; i++)
        krb_write_value_array(&list->elements, krb_float(vals[i]));
    krb_table_set(&self->fields, "m", 1, krb_obj_val((Obj *)list), false);
    return a[-1];
}

static KrbValue mat2_init(int n, KrbValue *a) { return mat_init_common(2, n, a); }
static KrbValue mat3_init(int n, KrbValue *a) { return mat_init_common(3, n, a); }
static KrbValue mat4_init(int n, KrbValue *a) { return mat_init_common(4, n, a); }

static KrbValue mat_add_sub(int n, KrbValue *a, double sign)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    int d = mat_dim(s->klass);
    if (n < 1 || !is_inst_of(a[0], s->klass)) { krb_raise_error("TypeError", "Matrix +/- requires same matrix dimension."); return krb_null(); }
    double A[16], B[16], C[16];
    mat_read(s, d, A);
    mat_read(AS_INSTANCE(a[0]), d, B);
    for (int i = 0; i < d * d; i++) C[i] = A[i] + sign * B[i];
    return make_mat(d, C);
}

static KrbValue mat_add(int n, KrbValue *a) { return mat_add_sub(n, a, 1.0); }
static KrbValue mat_sub(int n, KrbValue *a) { return mat_add_sub(n, a, -1.0); }

static KrbValue mat_mul(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    int d = mat_dim(s->klass);
    double A[16], B[16], C[16];
    mat_read(s, d, A);
    if (n < 1) { krb_raise_error("TypeError", "Matrix * expects a matrix, vector, or scalar."); return krb_null(); }

    bool isNum = false;
    double k = as_num(a[0], &isNum);
    if (isNum)
    {
        for (int i = 0; i < d * d; i++) C[i] = A[i] * k;
        return make_mat(d, C);
    }
    if (is_inst_of(a[0], s->klass))
    {
        mat_read(AS_INSTANCE(a[0]), d, B);
        for (int r = 0; r < d; r++)
            for (int c = 0; c < d; c++)
            {
                double sum = 0.0;
                for (int i = 0; i < d; i++) sum += A[r * d + i] * B[i * d + c];
                C[r * d + c] = sum;
            }
        return make_mat(d, C);
    }
    if (d == 2 && is_inst_of(a[0], clsVec2))
    {
        ObjInstance *v = AS_INSTANCE(a[0]);
        double x = inst_get_num(v, "x"), y = inst_get_num(v, "y");
        return make_vec2(A[0] * x + A[1] * y, A[2] * x + A[3] * y);
    }
    if (d == 3 && is_inst_of(a[0], clsVec2))
    {
        ObjInstance *v = AS_INSTANCE(a[0]);
        double x = inst_get_num(v, "x"), y = inst_get_num(v, "y");
        return make_vec2(A[0] * x + A[1] * y + A[2], A[3] * x + A[4] * y + A[5]);
    }
    if (d == 3 && is_inst_of(a[0], clsVec3))
    {
        ObjInstance *v = AS_INSTANCE(a[0]);
        double x = inst_get_num(v, "x"), y = inst_get_num(v, "y"), z = inst_get_num(v, "z");
        return make_vec3(A[0] * x + A[1] * y + A[2] * z,
                         A[3] * x + A[4] * y + A[5] * z,
                         A[6] * x + A[7] * y + A[8] * z);
    }
    if (d == 4 && is_inst_of(a[0], clsVec3))
    {
        ObjInstance *v = AS_INSTANCE(a[0]);
        double x = inst_get_num(v, "x"), y = inst_get_num(v, "y"), z = inst_get_num(v, "z");
        double w = A[12] * x + A[13] * y + A[14] * z + A[15];
        double invW = (fabs(w) > 1e-12) ? (1.0 / w) : 1.0;
        return make_vec3((A[0] * x + A[1] * y + A[2] * z + A[3]) * invW,
                         (A[4] * x + A[5] * y + A[6] * z + A[7]) * invW,
                         (A[8] * x + A[9] * y + A[10] * z + A[11]) * invW);
    }
    krb_raise_error("TypeError", "Incompatible right-hand operand for Matrix *.");
    return krb_null();
}

static KrbValue mat_eq(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    int d = mat_dim(s->klass);
    if (n < 1 || !is_inst_of(a[0], s->klass)) return krb_bool(false);
    double A[16], B[16];
    mat_read(s, d, A);
    mat_read(AS_INSTANCE(a[0]), d, B);
    for (int i = 0; i < d * d; i++)
        if (fabs(A[i] - B[i]) > 1e-9) return krb_bool(false);
    return krb_bool(true);
}

static KrbValue mat_transpose_val(ObjInstance *s)
{
    int d = mat_dim(s->klass);
    double A[16], T[16];
    mat_read(s, d, A);
    for (int r = 0; r < d; r++)
        for (int c = 0; c < d; c++)
            T[c * d + r] = A[r * d + c];
    return make_mat(d, T);
}

static double mat_det_raw(int d, const double *m)
{
    if (d == 2) return m[0] * m[3] - m[1] * m[2];
    if (d == 3)
        return m[0] * (m[4] * m[8] - m[5] * m[7])
             - m[1] * (m[3] * m[8] - m[5] * m[6])
             + m[2] * (m[3] * m[7] - m[4] * m[6]);
    /* Gaussian elimination for 4x4 */
    double a[4][4];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) a[r][c] = m[r * 4 + c];
    double det = 1.0;
    for (int i = 0; i < 4; i++)
    {
        int piv = i;
        for (int r = i + 1; r < 4; r++)
            if (fabs(a[r][i]) > fabs(a[piv][i])) piv = r;
        if (fabs(a[piv][i]) < 1e-12) return 0.0;
        if (piv != i)
        {
            for (int c = 0; c < 4; c++) { double tmp = a[i][c]; a[i][c] = a[piv][c]; a[piv][c] = tmp; }
            det = -det;
        }
        det *= a[i][i];
        for (int r = i + 1; r < 4; r++)
        {
            double f = a[r][i] / a[i][i];
            for (int c = i + 1; c < 4; c++) a[r][c] -= f * a[i][c];
        }
    }
    return det;
}

static KrbValue mat_inverse_val(ObjInstance *s)
{
    int d = mat_dim(s->klass);
    double A[16];
    mat_read(s, d, A);
    /* Gauss-Jordan inversion for 2x2, 3x3, 4x4 */
    double aug[4][8];
    for (int r = 0; r < d; r++)
    {
        for (int c = 0; c < d; c++)
        {
            aug[r][c] = A[r * d + c];
            aug[r][d + c] = (r == c) ? 1.0 : 0.0;
        }
    }
    for (int i = 0; i < d; i++)
    {
        int piv = i;
        for (int r = i + 1; r < d; r++)
            if (fabs(aug[r][i]) > fabs(aug[piv][i])) piv = r;
        if (fabs(aug[piv][i]) < 1e-12)
            return krb_null(); /* Singular matrix */
        if (piv != i)
            for (int c = 0; c < 2 * d; c++) { double tmp = aug[i][c]; aug[i][c] = aug[piv][c]; aug[piv][c] = tmp; }
        double div = aug[i][i];
        for (int c = 0; c < 2 * d; c++) aug[i][c] /= div;
        for (int r = 0; r < d; r++)
        {
            if (r == i) continue;
            double f = aug[r][i];
            for (int c = 0; c < 2 * d; c++) aug[r][c] -= f * aug[i][c];
        }
    }
    double inv[16];
    for (int r = 0; r < d; r++)
        for (int c = 0; c < d; c++) inv[r * d + c] = aug[r][d + c];
    return make_mat(d, inv);
}

static KrbValue mat_transpose_m(int n, KrbValue *a) { (void)n; return mat_transpose_val(AS_INSTANCE(a[-1])); }
static KrbValue mat_det_m(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double A[16];
    mat_read(s, mat_dim(s->klass), A);
    return krb_float(mat_det_raw(mat_dim(s->klass), A));
}
static KrbValue mat_inv_m(int n, KrbValue *a) { (void)n; return mat_inverse_val(AS_INSTANCE(a[-1])); }

static KrbValue mat_get_m(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    int d = mat_dim(s->klass);
    if (n < 2) { krb_raise_error("TypeError", "Mat.get(row, col) expects 2 Int arguments."); return krb_null(); }
    int r = (int)as_num(a[0], NULL), c = (int)as_num(a[1], NULL);
    if (r < 0 || r >= d || c < 0 || c >= d) { krb_raise_error("IndexError", "Matrix index out of bounds."); return krb_null(); }
    double A[16];
    mat_read(s, d, A);
    return krb_float(A[r * d + c]);
}

static KrbValue mat_str(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    int d = mat_dim(s->klass);
    double A[16];
    mat_read(s, d, A);
    char buf[512];
    int pos = snprintf(buf, sizeof(buf), "Mat%d([", d);
    for (int i = 0; i < d * d; i++)
        pos += snprintf(buf + pos, sizeof(buf) - (size_t)pos, "%s%g", i ? ", " : "", A[i]);
    snprintf(buf + pos, sizeof(buf) - (size_t)pos, "])");
    return krb_heap_string_copy(buf, strlen(buf));
}

/* Linear top-level helpers (dot, cross, mag, normalize, distance, lerp, transforms) */
static KrbValue lin_dot(int n, KrbValue *a)
{
    if (n < 2) { krb_raise_error("TypeError", "Linear.dot(a, b) expects two vectors."); return krb_null(); }
    if (is_inst_of(a[0], clsVec2) && is_inst_of(a[1], clsVec2))
    {
        ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
        return krb_float(inst_get_num(u, "x") * inst_get_num(v, "x") + inst_get_num(u, "y") * inst_get_num(v, "y"));
    }
    if (is_inst_of(a[0], clsVec3) && is_inst_of(a[1], clsVec3))
    {
        ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
        return krb_float(inst_get_num(u, "x") * inst_get_num(v, "x") +
                         inst_get_num(u, "y") * inst_get_num(v, "y") +
                         inst_get_num(u, "z") * inst_get_num(v, "z"));
    }
    krb_raise_error("TypeError", "Linear.dot expects two Vec2 or two Vec3.");
    return krb_null();
}

static KrbValue lin_cross(int n, KrbValue *a)
{
    if (n < 2 || !is_inst_of(a[0], clsVec3) || !is_inst_of(a[1], clsVec3))
    {
        krb_raise_error("TypeError", "Linear.cross(a, b) expects two Vec3.");
        return krb_null();
    }
    ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
    double ax = inst_get_num(u, "x"), ay = inst_get_num(u, "y"), az = inst_get_num(u, "z");
    double bx = inst_get_num(v, "x"), by = inst_get_num(v, "y"), bz = inst_get_num(v, "z");
    return make_vec3(ay * bz - az * by, az * bx - ax * bz, ax * by - ay * bx);
}

static KrbValue lin_mag(int n, KrbValue *a)
{
    if (n < 1) return krb_float(0.0);
    if (is_inst_of(a[0], clsVec2))
    {
        ObjInstance *u = AS_INSTANCE(a[0]);
        double x = inst_get_num(u, "x"), y = inst_get_num(u, "y");
        return krb_float(sqrt(x * x + y * y));
    }
    if (is_inst_of(a[0], clsVec3))
    {
        ObjInstance *u = AS_INSTANCE(a[0]);
        double x = inst_get_num(u, "x"), y = inst_get_num(u, "y"), z = inst_get_num(u, "z");
        return krb_float(sqrt(x * x + y * y + z * z));
    }
    krb_raise_error("TypeError", "Linear.mag expects a Vec2 or Vec3.");
    return krb_null();
}

static KrbValue lin_normalize(int n, KrbValue *a)
{
    if (n < 1) return krb_null();
    if (is_inst_of(a[0], clsVec2))
    {
        ObjInstance *u = AS_INSTANCE(a[0]);
        double x = inst_get_num(u, "x"), y = inst_get_num(u, "y"), m = sqrt(x * x + y * y);
        return (m > 1e-12) ? make_vec2(x / m, y / m) : make_vec2(0.0, 0.0);
    }
    if (is_inst_of(a[0], clsVec3))
    {
        ObjInstance *u = AS_INSTANCE(a[0]);
        double x = inst_get_num(u, "x"), y = inst_get_num(u, "y"), z = inst_get_num(u, "z"), m = sqrt(x * x + y * y + z * z);
        return (m > 1e-12) ? make_vec3(x / m, y / m, z / m) : make_vec3(0.0, 0.0, 0.0);
    }
    krb_raise_error("TypeError", "Linear.normalize expects a Vec2 or Vec3.");
    return krb_null();
}

static KrbValue lin_distance(int n, KrbValue *a)
{
    if (n < 2) { krb_raise_error("TypeError", "Linear.distance(a, b) expects two vectors."); return krb_null(); }
    if (is_inst_of(a[0], clsVec2) && is_inst_of(a[1], clsVec2))
    {
        ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
        double dx = inst_get_num(u, "x") - inst_get_num(v, "x");
        double dy = inst_get_num(u, "y") - inst_get_num(v, "y");
        return krb_float(sqrt(dx * dx + dy * dy));
    }
    if (is_inst_of(a[0], clsVec3) && is_inst_of(a[1], clsVec3))
    {
        ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
        double dx = inst_get_num(u, "x") - inst_get_num(v, "x");
        double dy = inst_get_num(u, "y") - inst_get_num(v, "y");
        double dz = inst_get_num(u, "z") - inst_get_num(v, "z");
        return krb_float(sqrt(dx * dx + dy * dy + dz * dz));
    }
    krb_raise_error("TypeError", "Linear.distance expects two Vec2 or two Vec3.");
    return krb_null();
}

static KrbValue lin_lerp(int n, KrbValue *a)
{
    if (n < 3) { krb_raise_error("TypeError", "Linear.lerp(a, b, t) expects 3 arguments."); return krb_null(); }
    double t = as_num(a[2], NULL);
    if (is_inst_of(a[0], clsVec2) && is_inst_of(a[1], clsVec2))
    {
        ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
        double ux = inst_get_num(u, "x"), uy = inst_get_num(u, "y");
        return make_vec2(ux + (inst_get_num(v, "x") - ux) * t, uy + (inst_get_num(v, "y") - uy) * t);
    }
    if (is_inst_of(a[0], clsVec3) && is_inst_of(a[1], clsVec3))
    {
        ObjInstance *u = AS_INSTANCE(a[0]), *v = AS_INSTANCE(a[1]);
        double ux = inst_get_num(u, "x"), uy = inst_get_num(u, "y"), uz = inst_get_num(u, "z");
        return make_vec3(ux + (inst_get_num(v, "x") - ux) * t,
                         uy + (inst_get_num(v, "y") - uy) * t,
                         uz + (inst_get_num(v, "z") - uz) * t);
    }
    krb_raise_error("TypeError", "Linear.lerp expects two Vec2 or two Vec3.");
    return krb_null();
}

static KrbValue lin_transpose(int n, KrbValue *a)
{
    if (n < 1 || !IS_INSTANCE(a[0]) || mat_dim(AS_INSTANCE(a[0])->klass) == 0)
    {
        krb_raise_error("TypeError", "Linear.transpose expects a Mat2, Mat3, or Mat4.");
        return krb_null();
    }
    return mat_transpose_val(AS_INSTANCE(a[0]));
}

static KrbValue lin_det(int n, KrbValue *a)
{
    if (n < 1 || !IS_INSTANCE(a[0]) || mat_dim(AS_INSTANCE(a[0])->klass) == 0)
    {
        krb_raise_error("TypeError", "Linear.det expects a Mat2, Mat3, or Mat4.");
        return krb_null();
    }
    ObjInstance *s = AS_INSTANCE(a[0]);
    int d = mat_dim(s->klass);
    double A[16];
    mat_read(s, d, A);
    return krb_float(mat_det_raw(d, A));
}

static KrbValue lin_inverse(int n, KrbValue *a)
{
    if (n < 1 || !IS_INSTANCE(a[0]) || mat_dim(AS_INSTANCE(a[0])->klass) == 0)
    {
        krb_raise_error("TypeError", "Linear.inverse expects a Mat2, Mat3, or Mat4.");
        return krb_null();
    }
    return mat_inverse_val(AS_INSTANCE(a[0]));
}

static KrbValue lin_translate2d(int n, KrbValue *a)
{
    double tx = (n >= 1) ? as_num(a[0], NULL) : 0.0;
    double ty = (n >= 2) ? as_num(a[1], NULL) : 0.0;
    double m[9] = {1, 0, tx, 0, 1, ty, 0, 0, 1};
    return make_mat(3, m);
}

static KrbValue lin_rotate2d(int n, KrbValue *a)
{
    double r = (n >= 1) ? as_num(a[0], NULL) : 0.0;
    double c = cos(r), s = sin(r);
    double m[9] = {c, -s, 0, s, c, 0, 0, 0, 1};
    return make_mat(3, m);
}

static KrbValue lin_scale2d(int n, KrbValue *a)
{
    double sx = (n >= 1) ? as_num(a[0], NULL) : 1.0;
    double sy = (n >= 2) ? as_num(a[1], NULL) : sx;
    double m[9] = {sx, 0, 0, 0, sy, 0, 0, 0, 1};
    return make_mat(3, m);
}

static KrbValue lin_translate3d(int n, KrbValue *a)
{
    double tx = (n >= 1) ? as_num(a[0], NULL) : 0.0;
    double ty = (n >= 2) ? as_num(a[1], NULL) : 0.0;
    double tz = (n >= 3) ? as_num(a[2], NULL) : 0.0;
    double m[16] = {1, 0, 0, tx, 0, 1, 0, ty, 0, 0, 1, tz, 0, 0, 0, 1};
    return make_mat(4, m);
}

static KrbValue lin_scale3d(int n, KrbValue *a)
{
    double sx = (n >= 1) ? as_num(a[0], NULL) : 1.0;
    double sy = (n >= 2) ? as_num(a[1], NULL) : sx;
    double sz = (n >= 3) ? as_num(a[2], NULL) : sx;
    double m[16] = {sx, 0, 0, 0, 0, sy, 0, 0, 0, 0, sz, 0, 0, 0, 0, 1};
    return make_mat(4, m);
}

/* ============================================================================
 * Complex Numbers (Math.Complex)
 * ============================================================================ */

static KrbValue make_complex(double re, double im)
{
    ObjInstance *inst = krb_new_instance(clsComplex);
    krb_table_set(&inst->fields, "re", 2, krb_float(re), false);
    krb_table_set(&inst->fields, "im", 2, krb_float(im), false);
    return krb_obj_val((Obj *)inst);
}

static KrbValue cplx_init(int n, KrbValue *a)
{
    ObjInstance *self = AS_INSTANCE(a[-1]);
    double re = (n >= 1) ? as_num(a[0], NULL) : 0.0;
    double im = (n >= 2) ? as_num(a[1], NULL) : 0.0;
    krb_table_set(&self->fields, "re", 2, krb_float(re), false);
    krb_table_set(&self->fields, "im", 2, krb_float(im), false);
    return a[-1];
}

static void cplx_unpack(KrbValue v, double *re, double *im, bool *ok)
{
    if (is_inst_of(v, clsComplex))
    {
        ObjInstance *c = AS_INSTANCE(v);
        *re = inst_get_num(c, "re");
        *im = inst_get_num(c, "im");
        *ok = true;
        return;
    }
    double num = as_num(v, ok);
    if (*ok) { *re = num; *im = 0.0; }
}

static KrbValue cplx_add(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double br = 0, bi = 0; bool ok = false;
    if (n >= 1) cplx_unpack(a[0], &br, &bi, &ok);
    if (!ok) { krb_raise_error("TypeError", "Complex + expects Complex or number."); return krb_null(); }
    return make_complex(inst_get_num(s, "re") + br, inst_get_num(s, "im") + bi);
}

static KrbValue cplx_sub(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double br = 0, bi = 0; bool ok = false;
    if (n >= 1) cplx_unpack(a[0], &br, &bi, &ok);
    if (!ok) { krb_raise_error("TypeError", "Complex - expects Complex or number."); return krb_null(); }
    return make_complex(inst_get_num(s, "re") - br, inst_get_num(s, "im") - bi);
}

static KrbValue cplx_mul(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double ar = inst_get_num(s, "re"), ai = inst_get_num(s, "im");
    double br = 0, bi = 0; bool ok = false;
    if (n >= 1) cplx_unpack(a[0], &br, &bi, &ok);
    if (!ok) { krb_raise_error("TypeError", "Complex * expects Complex or number."); return krb_null(); }
    return make_complex(ar * br - ai * bi, ar * bi + ai * br);
}

static KrbValue cplx_div(int n, KrbValue *a)
{
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double ar = inst_get_num(s, "re"), ai = inst_get_num(s, "im");
    double br = 0, bi = 0; bool ok = false;
    if (n >= 1) cplx_unpack(a[0], &br, &bi, &ok);
    double denom = br * br + bi * bi;
    if (!ok || denom == 0.0) { krb_raise_error("MathError", "Complex division by zero or invalid operand."); return krb_null(); }
    return make_complex((ar * br + ai * bi) / denom, (ai * br - ar * bi) / denom);
}

static KrbValue cplx_eq(int n, KrbValue *a)
{
    if (n < 1 || !is_inst_of(a[0], clsComplex)) return krb_bool(false);
    ObjInstance *s = AS_INSTANCE(a[-1]), *o = AS_INSTANCE(a[0]);
    return krb_bool(fabs(inst_get_num(s, "re") - inst_get_num(o, "re")) < 1e-9 &&
                    fabs(inst_get_num(s, "im") - inst_get_num(o, "im")) < 1e-9);
}

static KrbValue cplx_mag(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double r = inst_get_num(s, "re"), i = inst_get_num(s, "im");
    return krb_float(sqrt(r * r + i * i));
}

static KrbValue cplx_arg(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    return krb_float(atan2(inst_get_num(s, "im"), inst_get_num(s, "re")));
}

static KrbValue cplx_conj(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    return make_complex(inst_get_num(s, "re"), -inst_get_num(s, "im"));
}

static KrbValue cplx_str(int n, KrbValue *a)
{
    (void)n;
    ObjInstance *s = AS_INSTANCE(a[-1]);
    double r = inst_get_num(s, "re"), i = inst_get_num(s, "im");
    char buf[96];
    snprintf(buf, sizeof(buf), "%g %s %gi", r, i < 0 ? "-" : "+", fabs(i));
    return krb_heap_string_copy(buf, strlen(buf));
}

/* ============================================================================
 * Numerical Calculus (Math.Calc)
 * ============================================================================ */

static bool eval_fn1(KrbValue fn, double x, double *outY)
{
    KrbValue arg = krb_float(x);
    KrbValue res;
    char eName[64], eMsg[256];
    if (!krb_call_val(fn, 1, &arg, &res, eName, sizeof(eName), eMsg, sizeof(eMsg)))
    {
        krb_raise_error(eName, eMsg);
        return false;
    }
    bool ok = false;
    *outY = as_num(res, &ok);
    if (!ok)
    {
        krb_raise_error("TypeError", "Callback function in Math.Calc must return Int or Float.");
        return false;
    }
    return true;
}

static KrbValue calc_derive(int n, KrbValue *a)
{
    if (n < 2) { krb_raise_error("TypeError", "Calc.derive(f, x, h?) expects a Function and a number."); return krb_null(); }
    double x = as_num(a[1], NULL);
    double h = (n >= 3) ? as_num(a[2], NULL) : 1e-6;
    if (h <= 0.0) h = 1e-6;
    double y1 = 0, y2 = 0;
    if (!eval_fn1(a[0], x + h, &y1) || !eval_fn1(a[0], x - h, &y2))
        return krb_null();
    return krb_float((y1 - y2) / (2.0 * h));
}

static KrbValue calc_integrate(int n, KrbValue *a)
{
    if (n < 3) { krb_raise_error("TypeError", "Calc.integrate(f, a, b, steps?) expects Function, a, b."); return krb_null(); }
    double lo = as_num(a[1], NULL), hi = as_num(a[2], NULL);
    int steps = (n >= 4) ? (int)as_num(a[3], NULL) : 1000;
    if (steps < 2) steps = 2;
    if (steps % 2 != 0) steps++; /* Simpson's rule requires even step count */
    double h = (hi - lo) / (double)steps;
    double y0 = 0, yn = 0;
    if (!eval_fn1(a[0], lo, &y0) || !eval_fn1(a[0], hi, &yn))
        return krb_null();
    double sum = y0 + yn;
    for (int i = 1; i < steps; i++)
    {
        double yi = 0;
        if (!eval_fn1(a[0], lo + (double)i * h, &yi))
            return krb_null();
        sum += (i % 2 == 0 ? 2.0 : 4.0) * yi;
    }
    return krb_float(sum * h / 3.0);
}

static KrbValue calc_newton(int n, KrbValue *a)
{
    if (n < 2) { krb_raise_error("TypeError", "Calc.newton(f, x0, tol?, maxIter?) expects Function and x0."); return krb_null(); }
    double x = as_num(a[1], NULL);
    double tol = (n >= 3) ? as_num(a[2], NULL) : 1e-9;
    int maxIter = (n >= 4) ? (int)as_num(a[3], NULL) : 100;
    double h = 1e-6;
    for (int i = 0; i < maxIter; i++)
    {
        double fx = 0, fp = 0, fm = 0;
        if (!eval_fn1(a[0], x, &fx)) return krb_null();
        if (fabs(fx) < tol) return krb_float(x);
        if (!eval_fn1(a[0], x + h, &fp) || !eval_fn1(a[0], x - h, &fm)) return krb_null();
        double df = (fp - fm) / (2.0 * h);
        if (fabs(df) < 1e-14) return krb_null();
        double nextX = x - fx / df;
        if (fabs(nextX - x) < tol) return krb_float(nextX);
        x = nextX;
    }
    return krb_float(x);
}

static KrbValue calc_solve_linear(int n, KrbValue *a)
{
    if (n < 2 || !IS_LIST(a[0]) || !IS_LIST(a[1]))
    {
        krb_raise_error("TypeError", "Calc.solveLinear(A, b) expects a 2D List A and List b.");
        return krb_null();
    }
    ObjList *matA = AS_LIST(a[0]);
    ObjList *vecB = AS_LIST(a[1]);
    int dim = matA->elements.count;
    if (dim <= 0 || dim != vecB->elements.count)
    {
        krb_raise_error("ValueError", "Matrix A and vector b dimensions must match and be > 0.");
        return krb_null();
    }

    double *M = (double *)calloc((size_t)dim * (size_t)(dim + 1), sizeof(double));
    for (int r = 0; r < dim; r++)
    {
        if (!IS_LIST(matA->elements.values[r]) || AS_LIST(matA->elements.values[r])->elements.count != dim)
        {
            free(M);
            krb_raise_error("ValueError", "Matrix A must be square (N x N).");
            return krb_null();
        }
        ObjList *row = AS_LIST(matA->elements.values[r]);
        for (int c = 0; c < dim; c++)
            M[r * (dim + 1) + c] = as_num(row->elements.values[c], NULL);
        M[r * (dim + 1) + dim] = as_num(vecB->elements.values[r], NULL);
    }

    for (int i = 0; i < dim; i++)
    {
        int piv = i;
        for (int r = i + 1; r < dim; r++)
            if (fabs(M[r * (dim + 1) + i]) > fabs(M[piv * (dim + 1) + i])) piv = r;
        if (fabs(M[piv * (dim + 1) + i]) < 1e-12)
        {
            free(M);
            return krb_null(); /* Singular / no unique solution */
        }
        if (piv != i)
        {
            for (int c = i; c <= dim; c++)
            {
                double tmp = M[i * (dim + 1) + c];
                M[i * (dim + 1) + c] = M[piv * (dim + 1) + c];
                M[piv * (dim + 1) + c] = tmp;
            }
        }
        for (int r = i + 1; r < dim; r++)
        {
            double f = M[r * (dim + 1) + i] / M[i * (dim + 1) + i];
            for (int c = i; c <= dim; c++)
                M[r * (dim + 1) + c] -= f * M[i * (dim + 1) + c];
        }
    }

    double *x = (double *)calloc((size_t)dim, sizeof(double));
    for (int i = dim - 1; i >= 0; i--)
    {
        double sum = M[i * (dim + 1) + dim];
        for (int c = i + 1; c < dim; c++)
            sum -= M[i * (dim + 1) + c] * x[c];
        x[i] = sum / M[i * (dim + 1) + i];
    }

    ObjList *out = krb_new_list();
    for (int i = 0; i < dim; i++)
        krb_write_value_array(&out->elements, krb_float(x[i]));
    free(M);
    free(x);
    return krb_obj_val((Obj *)out);
}

/* ============================================================================
 * Statistics (Math.Stats)
 * ============================================================================ */

static int cmp_double(const void *pa, const void *pb)
{
    double a = *(const double *)pa, b = *(const double *)pb;
    return (a > b) - (a < b);
}

static KrbValue stats_mean(int n, KrbValue *a)
{
    if (n < 1 || !IS_LIST(a[0]) || AS_LIST(a[0])->elements.count == 0)
    {
        krb_raise_error("ValueError", "Stats.mean(list) expects a non-empty List.");
        return krb_null();
    }
    ObjList *l = AS_LIST(a[0]);
    double sum = 0.0;
    for (int i = 0; i < l->elements.count; i++)
        sum += as_num(l->elements.values[i], NULL);
    return krb_float(sum / (double)l->elements.count);
}

static KrbValue stats_median(int n, KrbValue *a)
{
    if (n < 1 || !IS_LIST(a[0]) || AS_LIST(a[0])->elements.count == 0)
    {
        krb_raise_error("ValueError", "Stats.median(list) expects a non-empty List.");
        return krb_null();
    }
    ObjList *l = AS_LIST(a[0]);
    int cnt = l->elements.count;
    double *arr = (double *)malloc(sizeof(double) * (size_t)cnt);
    for (int i = 0; i < cnt; i++)
        arr[i] = as_num(l->elements.values[i], NULL);
    qsort(arr, (size_t)cnt, sizeof(double), cmp_double);
    double med = (cnt % 2 == 1) ? arr[cnt / 2] : (arr[cnt / 2 - 1] + arr[cnt / 2]) * 0.5;
    free(arr);
    return krb_float(med);
}

static double calc_variance_raw(ObjList *l)
{
    int cnt = l->elements.count;
    double sum = 0.0;
    for (int i = 0; i < cnt; i++) sum += as_num(l->elements.values[i], NULL);
    double mean = sum / (double)cnt;
    double sq = 0.0;
    for (int i = 0; i < cnt; i++)
    {
        double d = as_num(l->elements.values[i], NULL) - mean;
        sq += d * d;
    }
    return sq / (double)cnt;
}

static KrbValue stats_variance(int n, KrbValue *a)
{
    if (n < 1 || !IS_LIST(a[0]) || AS_LIST(a[0])->elements.count == 0)
    {
        krb_raise_error("ValueError", "Stats.variance(list) expects a non-empty List.");
        return krb_null();
    }
    return krb_float(calc_variance_raw(AS_LIST(a[0])));
}

static KrbValue stats_stddev(int n, KrbValue *a)
{
    if (n < 1 || !IS_LIST(a[0]) || AS_LIST(a[0])->elements.count == 0)
    {
        krb_raise_error("ValueError", "Stats.stdDev(list) expects a non-empty List.");
        return krb_null();
    }
    return krb_float(sqrt(calc_variance_raw(AS_LIST(a[0]))));
}

static KrbValue stats_linreg(int n, KrbValue *a)
{
    if (n < 2 || !IS_LIST(a[0]) || !IS_LIST(a[1]))
    {
        krb_raise_error("TypeError", "Stats.linReg(xs, ys) expects two Lists.");
        return krb_null();
    }
    ObjList *lx = AS_LIST(a[0]), *ly = AS_LIST(a[1]);
    int cnt = lx->elements.count;
    if (cnt < 2 || cnt != ly->elements.count)
    {
        krb_raise_error("ValueError", "Stats.linReg requires two equal-length Lists with >= 2 points.");
        return krb_null();
    }
    double sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
    for (int i = 0; i < cnt; i++)
    {
        double x = as_num(lx->elements.values[i], NULL);
        double y = as_num(ly->elements.values[i], NULL);
        sx += x; sy += y; sxx += x * x; syy += y * y; sxy += x * y;
    }
    double denom = (double)cnt * sxx - sx * sx;
    double slope = (fabs(denom) > 1e-14) ? (((double)cnt * sxy - sx * sy) / denom) : 0.0;
    double intercept = (sy - slope * sx) / (double)cnt;
    double numR = (double)cnt * sxy - sx * sy;
    double denR = sqrt(fabs(((double)cnt * sxx - sx * sx) * ((double)cnt * syy - sy * sy)));
    double r = (denR > 1e-14) ? (numR / denR) : 0.0;

    ObjTable *res = krb_new_obj_table();
    krb_table_set(&res->fields, "slope", 5, krb_float(slope), false);
    krb_table_set(&res->fields, "intercept", 9, krb_float(intercept), false);
    krb_table_set(&res->fields, "r2", 2, krb_float(r * r), false);
    return krb_obj_val((Obj *)res);
}

/* ============================================================================
 * Registration
 * ============================================================================ */

static void reg_mat_methods(ObjClass *kl, NativeFn initFn)
{
    cls_set_fn(kl, "init", initFn);
    cls_set_fn(kl, "__op_add", mat_add);
    cls_set_fn(kl, "__op_sub", mat_sub);
    cls_set_fn(kl, "__op_mul", mat_mul);
    cls_set_fn(kl, "__op_eq", mat_eq);
    cls_set_fn(kl, "transpose", mat_transpose_m);
    cls_set_fn(kl, "det", mat_det_m);
    cls_set_fn(kl, "inverse", mat_inv_m);
    cls_set_fn(kl, "get", mat_get_m);
    cls_set_fn(kl, "toString", mat_str);
}

void krb_init_math_ext(ObjTable *mathTbl)
{
    /* Extra scalar functions on Std.Math */
    tbl_set_fn(mathTbl, "tan", m_tan);
    tbl_set_fn(mathTbl, "asin", m_asin);
    tbl_set_fn(mathTbl, "acos", m_acos);
    tbl_set_fn(mathTbl, "atan", m_atan);
    tbl_set_fn(mathTbl, "atan2", m_atan2);
    tbl_set_fn(mathTbl, "log", m_log);
    tbl_set_fn(mathTbl, "log10", m_log10);
    tbl_set_fn(mathTbl, "exp", m_exp);
    tbl_set_fn(mathTbl, "deg", m_deg);
    tbl_set_fn(mathTbl, "rad", m_rad);

    /* Math.Linear */
    ObjTable *linTbl = krb_new_obj_table();
    linTbl->isModule = true;

    clsVec2 = krb_new_class("Vec2");
    cls_set_fn(clsVec2, "init", vec2_init);
    cls_set_fn(clsVec2, "__op_add", vec2_add);
    cls_set_fn(clsVec2, "__op_sub", vec2_sub);
    cls_set_fn(clsVec2, "__op_mul", vec2_mul);
    cls_set_fn(clsVec2, "__op_div", vec2_div);
    cls_set_fn(clsVec2, "__op_eq", vec2_eq);
    cls_set_fn(clsVec2, "mag", vec2_mag);
    cls_set_fn(clsVec2, "normalize", vec2_norm);
    cls_set_fn(clsVec2, "dot", vec2_dot_m);
    cls_set_fn(clsVec2, "toString", vec2_str);

    clsVec3 = krb_new_class("Vec3");
    cls_set_fn(clsVec3, "init", vec3_init);
    cls_set_fn(clsVec3, "__op_add", vec3_add);
    cls_set_fn(clsVec3, "__op_sub", vec3_sub);
    cls_set_fn(clsVec3, "__op_mul", vec3_mul);
    cls_set_fn(clsVec3, "__op_div", vec3_div);
    cls_set_fn(clsVec3, "__op_eq", vec3_eq);
    cls_set_fn(clsVec3, "mag", vec3_mag);
    cls_set_fn(clsVec3, "normalize", vec3_norm);
    cls_set_fn(clsVec3, "dot", vec3_dot_m);
    cls_set_fn(clsVec3, "cross", vec3_cross_m);
    cls_set_fn(clsVec3, "toString", vec3_str);

    clsMat2 = krb_new_class("Mat2");
    reg_mat_methods(clsMat2, mat2_init);
    clsMat3 = krb_new_class("Mat3");
    reg_mat_methods(clsMat3, mat3_init);
    clsMat4 = krb_new_class("Mat4");
    reg_mat_methods(clsMat4, mat4_init);

    krb_table_set(&linTbl->fields, "Vec2", 4, krb_obj_val((Obj *)clsVec2), false);
    krb_table_set(&linTbl->fields, "Vec3", 4, krb_obj_val((Obj *)clsVec3), false);
    krb_table_set(&linTbl->fields, "Mat2", 4, krb_obj_val((Obj *)clsMat2), false);
    krb_table_set(&linTbl->fields, "Mat3", 4, krb_obj_val((Obj *)clsMat3), false);
    krb_table_set(&linTbl->fields, "Mat4", 4, krb_obj_val((Obj *)clsMat4), false);

    tbl_set_fn(linTbl, "dot", lin_dot);
    tbl_set_fn(linTbl, "cross", lin_cross);
    tbl_set_fn(linTbl, "mag", lin_mag);
    tbl_set_fn(linTbl, "normalize", lin_normalize);
    tbl_set_fn(linTbl, "distance", lin_distance);
    tbl_set_fn(linTbl, "lerp", lin_lerp);
    tbl_set_fn(linTbl, "transpose", lin_transpose);
    tbl_set_fn(linTbl, "det", lin_det);
    tbl_set_fn(linTbl, "inverse", lin_inverse);
    tbl_set_fn(linTbl, "translate2D", lin_translate2d);
    tbl_set_fn(linTbl, "rotate2D", lin_rotate2d);
    tbl_set_fn(linTbl, "scale2D", lin_scale2d);
    tbl_set_fn(linTbl, "translate3D", lin_translate3d);
    tbl_set_fn(linTbl, "scale3D", lin_scale3d);
    krb_table_set(&mathTbl->fields, "Linear", 6, krb_obj_val((Obj *)linTbl), false);

    /* Math.Complex (native class directly callable as Math.Complex(re, im)) */
    clsComplex = krb_new_class("Complex");
    cls_set_fn(clsComplex, "init", cplx_init);
    cls_set_fn(clsComplex, "__op_add", cplx_add);
    cls_set_fn(clsComplex, "__op_sub", cplx_sub);
    cls_set_fn(clsComplex, "__op_mul", cplx_mul);
    cls_set_fn(clsComplex, "__op_div", cplx_div);
    cls_set_fn(clsComplex, "__op_eq", cplx_eq);
    cls_set_fn(clsComplex, "mag", cplx_mag);
    cls_set_fn(clsComplex, "arg", cplx_arg);
    cls_set_fn(clsComplex, "conj", cplx_conj);
    cls_set_fn(clsComplex, "toString", cplx_str);
    krb_table_set(&mathTbl->fields, "Complex", 7, krb_obj_val((Obj *)clsComplex), false);

    /* Math.Calc */
    ObjTable *calcTbl = krb_new_obj_table();
    calcTbl->isModule = true;
    tbl_set_fn(calcTbl, "derive", calc_derive);
    tbl_set_fn(calcTbl, "integrate", calc_integrate);
    tbl_set_fn(calcTbl, "newton", calc_newton);
    tbl_set_fn(calcTbl, "solveLinear", calc_solve_linear);
    krb_table_set(&mathTbl->fields, "Calc", 4, krb_obj_val((Obj *)calcTbl), false);

    /* Math.Stats */
    ObjTable *statsTbl = krb_new_obj_table();
    statsTbl->isModule = true;
    tbl_set_fn(statsTbl, "mean", stats_mean);
    tbl_set_fn(statsTbl, "median", stats_median);
    tbl_set_fn(statsTbl, "variance", stats_variance);
    tbl_set_fn(statsTbl, "stdDev", stats_stddev);
    tbl_set_fn(statsTbl, "linReg", stats_linreg);
    krb_table_set(&mathTbl->fields, "Stats", 5, krb_obj_val((Obj *)statsTbl), false);
}

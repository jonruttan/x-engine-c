/*
 * # Common Stubs for Unit Tests
 *
 * Provides dummy implementations for symbols not under test.
 * Each test defines STUB_* macros before including this file
 * to select which stubs are needed.
 *
 * Usage:
 *   #define STUB_X_PRIM
 *   #define STUB_X_BASE_ERROR
 *   #include "helper-stubs.c"
 */
#ifndef HELPER_STUBS_C
#define HELPER_STUBS_C

#ifdef STUB_X_PRIM
void x_callable_bind(x_obj_t *p_base, x_char_t *name, x_fn_t fn) {}
/* The slot table in x-eval.c names the collector's phases. */
x_obj_t *x_heap_mark_phase(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_heap_sweep_phase(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_PROCEDURE
x_obj_t *x_type_procedure_call(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_OPERATIVE
x_obj_t *x_type_operative_call(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_LIST
/* Link-only: base/eval specs compile x_eval_list (x-eval.c) and
 * x_env_extend (x-env.c) but never call them -- they stub the list type and
 * the procedure/operative call paths that would. */
x_obj_t *x_make_list(x_obj_t *p_base, x_obj_flag_t flags, void *p1, void *p2)
	{ return x_mkspair(p_base, flags, (x_obj_t *)p1, (x_obj_t *)p2); }
#endif

#ifdef STUB_X_EVAL
/* Each takes an argument vector, as the routine it stands for does. */
x_obj_t *x_eval(x_obj_t *p_base, x_obj_t *p_args) { return x_obj(p_args[0]); }
x_obj_t *x_eval_list(x_obj_t *p_base, x_obj_t *p_args) { return x_obj(p_args[0]); }
x_obj_t *x_eval_args(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_eval_unstack(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_eval_body(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_eval_body_tco(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_eval_tco_trampoline(x_obj_t *p_base, x_obj_t *p_args) { return x_obj(p_args[0]); }
x_obj_t *x_eval_op_body(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_BASE_ERROR
void x_eval_error(x_obj_t *p_base, x_char_t *message, x_obj_t *p_obj) { }
#endif

#ifdef STUB_X_TOKEN
x_obj_t *x_token_read(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_token_write(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
/* The slot table in x-eval.c names these two, so they must link. */
x_obj_t *x_token_analyse(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_token_delimit(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
/* The clean-EOF sentinel x_eval_load compares against (x-token.c). */
x_satom_t x_token_eof_prim = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { .i = 0 });
#endif

#ifdef STUB_X_HEAP
#include "x-heap.h"
x_obj_t *x_heap_mark(x_obj_t *p_base, x_obj_t *p_obj, x_obj_flag_t flags,
	x_fn_t p_mark_fn) { return NULL; }
#endif

#ifdef STUB_X_OBJ_OBJ
x_satom_t x_eval_obj = x_obj_set(NULL, X_OBJ_FLAG_NONE,
	{.s = (x_char_t *)"BASE"});
/* The slot table names the allocation routine, and a call with no slot
 * vector falls back to it. */
x_obj_t *x_eval_alloc(x_obj_t *p_base, x_obj_t *p_args)
{
	return x_obj_alloc(p_base, x_obj(p_args[0]),
		(x_obj_flag_t)p_args[1].i, (size_t)p_args[2].i);
}
#endif

/* x_obj_meta_extra needed by ext/x-expr/src/x-obj.c alloc/free;
   skip if src/x-obj/obj.c already provides it */
#ifndef X_OBJ_META_EXTRA_DEFINED
#define X_OBJ_META_EXTRA_DEFINED
size_t x_obj_meta_extra = 0;
#endif

#ifdef STUB_X_STR
x_obj_t *x_make_str(x_obj_t *p_base, x_obj_flag_t flags,
	x_char_t *str) { return NULL; }
#endif

#ifdef STUB_X_INT
x_obj_t *x_make_int(x_obj_t *p_base, x_obj_flag_t flags,
	x_int_t i) { return NULL; }
#endif

#ifdef STUB_X_SYMBOL
x_obj_t *x_make_symbol(x_obj_t *p_base, x_obj_flag_t flags,
	x_char_t *s) { return NULL; }
#endif

/* x_env_lookup asks the intern table for a base's own symbol when an
 * identity lookup at the root misses (x-env.c).  A spec without the symbol
 * type never gets that far and links this instead. */
#if defined(STUB_X_SYMBOL) || defined(STUB_X_SYMBOL_FIND)
x_obj_t *x_type_symbol_find(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_PRIM_REGISTER
x_obj_t *x_prim_core_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_arith_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_pred_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_string_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_io_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_heap_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_image_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_base_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_buffer_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_iter_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_type_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_ffi_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_prim_callcc_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_syntax_binding_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_syntax_closure_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_syntax_control_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
x_obj_t *x_syntax_quote_register(x_obj_t *p_base, x_obj_t *p_args) { return p_base; }
#endif

#ifdef STUB_X_PRIM_SHADOW
#endif

/* Legacy alias */
#ifdef STUB_X_PRIM_FLAG1
#endif

#ifdef STUB_X_TYPE_PRIM
x_obj_t *x_type_prim_type_name(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_type_prim_units(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_type_prim_length(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
/* Link-only: x-eval.c's slot table names them (x-type/prim.c). */
x_obj_t *x_callable_call(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
x_obj_t *x_callable_apply(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_OBJ_PRIM_CALL
/* Link-only: x-eval.c's slot table names it (x-obj/prim.c). */
x_obj_t *x_obj_prim_call(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_TYPE_DISPLAY
x_obj_t *x_type_display(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_TYPE_WRITE
x_obj_t *x_type_write(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_TOKEN_DISPLAY
x_obj_t *x_token_display(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#ifdef STUB_X_PROCEDURE_APPLY
x_obj_t *x_type_procedure_apply(x_obj_t *p_base, x_obj_t *p_args) { return NULL; }
#endif

#endif /* HELPER_STUBS_C */

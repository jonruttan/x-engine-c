/**
 * @file x-type/procedure.c
 * @brief Procedure (applicative closure) type implementation.
 * @author Jon Ruttan (jonruttan@gmail.com)
 * @copyright 2026 Jon Ruttan
 * @license MIT No Attribution (MIT-0)
 */
/*
 *     ., .,
 *     {O,O}
 *     (   )
 *      " "
 */
#include "x-type/procedure.h"
#include "x-eval-slots.h"
#include "x-eval.h"
#include "x-env.h"
#include "x-tco.h"
#include "x-heap.h"
#include "x-obj/prim.h"
#include "x-prim.h"

/**
 * GC mark callback for procedure objects.
 *
 * Only marks slot 1 (state list), not slot 0 (fn ptr).
 *
 * @details
 * Procedure heap layout has two data slots:
 * @code
 *   x_obj_data_i(p_obj, 0)  =  fn_ptr   (raw C pointer, NOT a heap obj)
 *   x_obj_data_i(p_obj, 1)  =  state    (pair tree -- must be marked)
 * @endcode
 * Slot 0 is skipped because it holds a raw x_fn_t cast to x_obj_t*.
 * Passing it to x_heap_tree_mark would chase an invalid heap pointer
 * and corrupt the mark bitmap or segfault.  Only slot 1 (the state
 * pair list) contains GC-managed objects that need marking.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- (object . (flags))
 * @return NULL always
 *
 * @see x_type_procedure_call for the callable stored in slot 0
 */
static x_obj_t *x_type_procedure_mark(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_obj = x_firstobj(p_args);
	x_obj_flag_t flags = (x_obj_flag_t)x_firstint(x_restobj(p_args));
	x_heap_tree_mark(p_base, x_obj(x_obj_data_i(p_obj, 1)), flags);
	return NULL;
}

static x_satom_t x_type_procedure_mark_prim = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { (x_obj_t *)&x_type_procedure_mark });
static x_satom_t x_type_procedure_units_obj = x_obj_set(NULL, X_OBJ_FLAG_NONE, { .i = 2 });

x_satom_t x_type_procedure_name = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { .s = (x_char_t *)X_TYPE_PROCEDURE_NAME }),
	x_type_procedure_make_prim = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { (x_obj_t *)&x_type_procedure_make }),
	x_type_procedure_call_prim = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { (x_obj_t *)&x_type_procedure_call }),
	x_type_procedure_struct_prim = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { (x_obj_t *)&x_type_procedure_struct });

/**
 * Allocate a new procedure (closure) on the heap.
 *
 * Builds the state list (params . (body . env)) and stores it in slot 1
 * of the two-unit callable layout.
 *
 * @param p_base   x_obj_t*    -- Base (execution context)
 * @param flags    x_obj_flag_t -- Object flags (e.g. X_OBJ_FLAG_WRAP)
 * @param p_params x_obj_t*    -- Formal parameter tree
 * @param p_body   x_obj_t*    -- Body expression list
 * @param p_env    x_obj_t*    -- Captured lexical environment
 * @return Heap-allocated procedure object
 *
 * @note Constructor direction is DELIBERATELY the reverse of the simple
 *       atom/int/ptr types (#248) -- see x_make_operative.  A procedure
 *       carries four fields and this is the hot path (x_mkproc, called on
 *       every fn form via closure.c), so it builds the state tree
 *       directly; x_type_procedure_make -- the rare generic handler --
 *       adapts an arg list to it.
 */
x_obj_t *x_make_procedure(x_obj_t *p_base, x_obj_flag_t flags,
	x_obj_t *p_params, x_obj_t *p_body, x_obj_t *p_env)
{
	x_obj_t *p_type = x_type_procedure_register(p_base, p_base),
		*p_s2 = x_mkspair(p_base, X_OBJ_FLAG_NONE, p_body, p_env),
		*p_state = x_mkspair(p_base, X_OBJ_FLAG_NONE, p_params, p_s2);

	return x_obj_make(p_base, p_type, flags, X_OBJ_LENGTH_PAIR,
		(x_fn_t)x_type_procedure_call, p_state);
}

/**
 * Build the PROCEDURE type struct descriptor.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Unused
 * @return Type struct pair list
 */
/* Image save (docs/state-image-format.md): this type's payload, unit by
 * unit, by label. */
x_obj_t *x_type_procedure_save(x_obj_t *p_base, x_obj_t *p_args)
{
	static const int labels[] = { X_TYPE_UNIT_FOREIGN, X_TYPE_UNIT_REF };
	x_obj_t *p_obj = x_firstobj(p_args);
	x_obj_t *p_buf = x_firstobj(x_restobj(p_args));

	return x_type_save_units(p_obj, (x_int_t *)x_firstptr(p_buf), 2, labels, 2);
}
x_satom_t x_type_procedure_save_prim = x_obj_set(x_type_atom_obj, X_OBJ_FLAG_NONE, { (x_obj_t *)&x_type_procedure_save });

x_obj_t *x_type_procedure_struct(x_obj_t *p_base, x_obj_t *p_args)
{
	struct x_type_t type = {
		.p_save = (x_obj_t *)x_type_procedure_save_prim,
		.p_name = x_type_procedure_name,
		.p_units = (x_obj_t *)&x_type_procedure_units_obj,
		.p_make = x_type_procedure_make_prim,
		.p_call = x_type_procedure_call_prim,
		.p_mark = x_type_procedure_mark_prim
	};

	return x_type_struct_make(p_base, type);
}

/**
 * Register (or retrieve) the PROCEDURE type struct on p_base.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Unused
 * @return The registered type struct object
 */
x_obj_t *x_type_procedure_register(x_obj_t *p_base, x_obj_t *p_args)
{
	x_spair_t args[2] = {
		x_obj_set(NULL, X_OBJ_FLAG_NONE, { x_type_procedure_name }, { (x_obj_t *)(args + 1) }),
		x_obj_set(NULL, X_OBJ_FLAG_NONE, { x_type_procedure_struct_prim }, { NULL })
	};

	return x_type_struct_get(p_base, (x_obj_t *)args);
}

/**
 * Type-dispatch make callback: construct a procedure from x-lang args.
 *
 * Expects args: (params body env [flags]).
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Construction arguments
 * @return New procedure object
 */
x_obj_t *x_type_procedure_make(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_params = x_0(p_args),
		*p_body = x_01(p_args),
		*p_env = x_011(p_args);
	x_obj_flag_t flags = x_obj_isnil(p_base, x_111(p_args))
		? 0 : x_firstint(x_0(x_111(p_args)));

	return x_make_procedure(p_base, flags,
		x_firstobj(p_params), x_firstobj(p_body), x_firstobj(p_env));
}

/**
 * Evaluate a call's arguments and make the environment its body runs in.
 *
 * One level of recursion an argument: the value is held in a stack pair
 * linked after the one before it, and the last level extends the closure's
 * environment over the finished list, so the arguments never reach the
 * heap as a list.  The pairs carry a NULL type slot, as the self-passing
 * head does, and x_env_extend materializes them when a variadic parameter
 * binds the spine itself.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Argument vector: (procedure, unevaluated-args,
 *                            head, last), where head is the stack pair
 *                            holding the procedure and last the pair the
 *                            next value links after
 * @return The body's environment
 * @see x_eval_list for the heap list this stands in for
 */
x_obj_t *x_type_procedure_extend(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_proc = x_obj(p_args[0]);
	x_obj_t *p_exprs = x_obj(p_args[1]);
	x_obj_t *p_head = x_obj(p_args[2]);
	x_obj_t *p_last = x_obj(p_args[3]);
	x_obj_t *p_env;
	x_obj_t **p_cell = x_heap_root_slot(p_base);
	x_spair_t root = x_obj_set((x_obj_t *)x_type_pair_obj, X_OBJ_FLAG_NONE,
		{ NULL }, { NULL });
	x_spair_t link = x_obj_set(NULL, X_OBJ_FLAG_NONE, { NULL }, { NULL });

	if (x_obj_isnil(p_base, p_exprs)) {
		return x_eval_call(p_base, X_SLOT_ENV_EXTEND, x_argrun({ .p = x_procenv(p_proc) }, { .p = x_procparams(p_proc) }, { .p = p_head }));
	}

	x_eval_spine_guard(p_base, p_exprs);

	/* Root the remaining expressions, then the value beside them. */
	x_firstobj((x_obj_t *)root) = p_exprs;
	x_heap_root_push(p_cell, root);

	x_restobj((x_obj_t *)root) = x_eval_call(p_base, X_SLOT_EVAL, x_argrun({ .p = x_firstobj(p_exprs) }));
	x_firstobj((x_obj_t *)link) = x_restobj((x_obj_t *)root);
	x_restobj(p_last) = (x_obj_t *)link;

	p_env = x_type_procedure_extend(p_base, x_argrun({ .p = p_proc }, { .p = x_restobj(p_exprs) }, { .p = p_head }, { .p = (x_obj_t *)link }));

	x_heap_root_pop(p_cell);

	return p_env;
}

/**
 * Type-dispatch call callback: evaluate a procedure application (TCO).
 *
 * For wrapped combiners (applicatives), dispatches to the underlying
 * combiner with evaluated arguments.  For plain closures, extends the
 * environment, pushes a save-stack frame, and enters the body via TCO.
 *
 * @details
 * Two dispatch paths based on X_OBJ_FLAG_WRAP:
 *
 * **Wrapped applicative** (WRAP flag set): The procedure is a thin
 * wrapper around another combiner stored in the @c env slot.  Args are
 * evaluated, then the underlying combiner is called via x_obj_prim_call.
 * This is how @c (wrap op) creates an applicative from an operative.
 *
 * **Plain closure** (no WRAP flag): Makes a child of the closure's
 * environment with the parameters bound, pushes the caller's environment
 * onto the save-stack, makes the child current, and enters the body via
 * x_eval_body_tco for tail-call optimization -- the trampoline loop in
 * x_eval makes the saved environment current again when the TCO chain
 * completes.
 *
 * While the eval-list slot holds x_eval_list the arguments are evaluated
 * into stack pairs (x_type_procedure_extend) and no list is made.  While
 * the eval-body-tco slot holds x_eval_body_tco a body of one form is
 * handed to the trampoline directly: nothing runs between the push and
 * the pop of its save-stack entry, so none is made.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- (procedure . unevaluated-args)
 * @return Result of the procedure body
 * @see x_type_procedure_apply for the non-TCO path
 */
x_obj_t *x_type_procedure_call(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_proc = x_firstobj(p_args),
		*p_unevaluated_args = x_restobj(p_args),
		*p_evaled_args;
	x_obj_t *p_combiner;
	x_obj_t *p_call_args;
	x_obj_t *p_body = x_procbody(p_proc);
	x_obj_t *p_env;
	/* Self-passing stack pair (zero allocation).  Safe across the TCO
	 * deferral below because x_env_extend materializes this head on the
	 * heap if a bare-variadic param binds the spine itself. */
	x_spair_t sp = x_obj_set(NULL, X_OBJ_FLAG_NONE, { p_proc }, { NULL });

	/* Wrapped combiner: dispatch to underlying combiner with eval'd args. */
	if (x_obj_flags(p_proc) & X_OBJ_FLAG_WRAP) {
		p_evaled_args = x_eval_call_or(p_base, X_SLOT_EVAL_LIST, x_eval_list, x_argrun({ .p = p_unevaluated_args }));
		p_combiner = x_procenv(p_proc);
		p_call_args = x_mkspair(p_base, X_OBJ_FLAG_NONE, p_combiner, p_evaled_args);

		return x_eval_call_or(p_base, X_SLOT_OBJ_PRIM_CALL, x_obj_prim_call, x_argrun({ .p = p_call_args }));
	}

	/* The body runs in a child of the closure's environment. */
	if (x_eval_slots_isset(p_base)
		&& x_eval_slot(p_base, X_SLOT_EVAL_LIST) == x_eval_list) {
		p_env = x_type_procedure_extend(p_base, x_argrun({ .p = p_proc }, { .p = p_unevaluated_args }, { .p = (x_obj_t *)sp }, { .p = (x_obj_t *)sp }));
	} else {
		/* Eval each argument in the current env. */
		x_restobj((x_obj_t *)sp) = x_eval_call_or(p_base, X_SLOT_EVAL_LIST, x_eval_list, x_argrun({ .p = p_unevaluated_args }));
		p_env = x_eval_call_or(p_base, X_SLOT_ENV_EXTEND, x_env_extend, x_argrun({ .p = x_procenv(p_proc) }, { .p = x_procparams(p_proc) }, { .p = (x_obj_t *)sp }));
	}

#if !defined(X_COV) && !defined(X_PROFILE)
	/* A body of one form: its tail is all of it.  A coverage or profile
	 * build leaves it to x_eval_body_tco, which marks the body cell. */
	if (x_eval_slots_isset(p_base)
		&& x_eval_slot(p_base, X_SLOT_EVAL_BODY_TCO) == x_eval_body_tco
		&& ! x_obj_isnil(p_base, p_body)) {
		x_eval_spine_guard(p_base, p_body);

		if (x_obj_isnil(p_base, x_restobj(p_body))
			&& ! x_obj_isnil(p_base, x_firstobj(p_body))) {
			x_firstobj(x_eval_field_tco_expr(p_base)) = x_firstobj(p_body);

			if (x_obj_isnil(p_base,
				x_firstobj(x_eval_field_tco_env(p_base)))) {
				/* Hand the trampoline the environment to restore. */
				x_firstobj(x_eval_field_tco_env(p_base))
					= x_eval_field_env(p_base);
			}

			x_eval_field_env(p_base) = p_env;

			return NULL;
		}
	}
#endif /* !X_COV && !X_PROFILE */

	/* Push the caller's environment onto the save-stack; the trampoline
	 * makes it current again after the body's tail. */
	x_tco_env_save(p_base);

	x_eval_field_env(p_base) = p_env;

	return x_eval_call_or(p_base, X_SLOT_EVAL_BODY_TCO, x_eval_body_tco, x_argrun({ .p = p_body }));
}

/**
 * Non-TCO apply path for (apply f args).
 *
 * Arguments are already evaluated.  Saves and restores the full
 * environment state around body evaluation.
 *
 * @details
 * Unlike x_type_procedure_call, this path does NOT use the TCO
 * trampoline.  It calls x_eval_body (not x_eval_body_tco), which
 * means the C call stack grows with each nested apply.  This is
 * necessary because @c apply is called from contexts where the
 * caller needs the result immediately (e.g. map, fold, for-each).
 *
 * The current environment is saved to a local before body evaluation
 * and made current again afterward.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- (procedure . evaluated-args)
 * @return Result of the procedure body
 * @see x_type_procedure_call for the TCO path
 */
x_obj_t *x_type_procedure_apply(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_proc = x_firstobj(p_args),
		*p_result,
		*p_saved_env = x_eval_field_env(p_base);

	/* Self-passing, then the body's own environment: a child of the
	 * closure's. */
	{
	x_spair_t sp = x_obj_set(NULL, X_OBJ_FLAG_NONE,
		{ p_proc }, { x_restobj(p_args) });
	x_eval_field_env(p_base) = x_eval_call_or(p_base, X_SLOT_ENV_EXTEND, x_env_extend, x_argrun({ .p = x_procenv(p_proc) }, { .p = x_procparams(p_proc) }, { .p = (x_obj_t *)&sp }));
	}

	p_result = x_eval_call_or(p_base, X_SLOT_EVAL_BODY, x_eval_body, x_argrun({ .p = x_procbody(p_proc) }));

	x_eval_field_env(p_base) = p_saved_env;

	return p_result;
}

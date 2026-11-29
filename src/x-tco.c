/** @file x-tco.c
 *  @brief The environment save and restore around a tail call.
 *  @author Jon Ruttan (jonruttan@gmail.com)
 *  @copyright 2026 Jon Ruttan
 *  @license MIT No Attribution (MIT-0)
 */
/*
 *     ., .,
 *     {O,O}
 *     (   )
 *      " "
 */
#include "x-tco.h"
#include "x-eval.h"

/* Part of the evaluator engine (see x-eval.c): unit tests that exercise only
 * the base layer omit it by defining STUB_X_EVAL or X_EVAL_OWN before
 * #including this file. */
#if !defined(STUB_X_EVAL) && !defined(X_EVAL_OWN)
/**
 * Push the current environment onto the save-stack and return it.
 *
 * A procedure call and eval-with-env snapshot the environment this way
 * before making another one current; the trampoline, or x_eval_body_tco's
 * early exits, put it back with x_tco_restore().  The environment is a
 * value, so the snapshot is the pointer and nothing else -- there is no
 * boundary, tree or shadow list to carry beside it.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @return x_obj_t* -- The environment pushed
 * @see x_tco_restore
 */
x_obj_t *x_tco_env_save(x_obj_t *p_base)
{
	x_obj_t *p_env = x_eval_field_env(p_base);

	x_eval_field_save_stack(p_base) = x_mkspair(p_base, X_OBJ_FLAG_NONE,
		p_env, x_eval_field_save_stack(p_base));

	return p_env;
}

/**
 * Make @p p_env the current environment.
 *
 * Does NOT touch the save-stack -- a caller that took the environment from
 * the save-stack top pops it separately.  This is the single restore used
 * by both trampoline exit points (x_eval, x_eval_tco_trampoline),
 * x_eval_body_tco's early-exit paths, eval-with-env, and the operative
 * return.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_env   x_obj_t* -- The environment to make current
 * @see x_tco_env_save
 */
void x_tco_restore(x_obj_t *p_base, x_obj_t *p_env)
{
	x_eval_field_env(p_base) = p_env;
}

/**
 * Pop the save-stack and return the environment its top held.
 *
 * Does NOT make it current -- the caller hands it to x_tco_restore() or
 * to x_tco_defer().
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @return x_obj_t* -- The environment popped
 * @see x_tco_env_save
 */
x_obj_t *x_tco_env_pop(x_obj_t *p_base)
{
	x_obj_t *p_env = x_firstobj(x_eval_field_save_stack(p_base));

	x_eval_field_save_stack(p_base)
		= x_restobj(x_eval_field_save_stack(p_base));

	return p_env;
}

/**
 * Hand a body's tail to the trampoline.
 *
 * Stores @p p_expr in tco-expr.  A nil tail is no tail: no trampoline
 * iteration follows, so @p p_env is made current here.  Otherwise
 * @p p_env goes to tco-env for the trampoline to restore, unless a prior
 * TCO iteration already set one, which is kept.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_expr  x_obj_t* -- The tail expression
 * @param p_env   x_obj_t* -- The environment to make current after it
 */
void x_tco_defer(x_obj_t *p_base, x_obj_t *p_expr, x_obj_t *p_env)
{
	x_firstobj(x_eval_field_tco_expr(p_base)) = p_expr;

	if (x_obj_isnil(p_base, p_expr)) {
		x_tco_restore(p_base, p_env);
	} else if (x_obj_isnil(p_base,
		x_firstobj(x_eval_field_tco_env(p_base)))) {
		x_firstobj(x_eval_field_tco_env(p_base)) = p_env;
	}
}

/**
 * Enter a body in its environment, the caller's to be current after it.
 *
 * A body of one form is its own tail: nothing runs before it, so it is
 * handed to the trampoline with the caller's environment and the
 * save-stack is left alone.  Any other body has the caller's environment
 * pushed onto the save-stack and goes through the eval-body-tco slot.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_body  x_obj_t* -- The body, a list of forms
 * @param p_env   x_obj_t* -- The environment the body runs in
 * @return x_obj_t* -- What the body routine returns; NULL for a deferred tail
 * @see x_tco_defer
 */
x_obj_t *x_tco_enter(x_obj_t *p_base, x_obj_t *p_body, x_obj_t *p_env)
{
	x_obj_t *p_caller = x_eval_field_env(p_base);

	if ( ! x_obj_isnil(p_base, p_body)) {
		/* A body is user-supplied: an atom ends a dotted one (#487). */
		x_eval_spine_guard(p_base, p_body);

		if (x_obj_isnil(p_base, x_restobj(p_body))) {
#if defined(X_COV) || defined(X_PROFILE)
			x_eval_reached(p_body);
#endif
			x_eval_field_env(p_base) = p_env;
			x_tco_defer(p_base, x_firstobj(p_body), p_caller);

			return NULL;
		}
	}

	x_tco_env_save(p_base);
	x_eval_field_env(p_base) = p_env;

	return x_eval_call_or(p_base, X_SLOT_EVAL_BODY_TCO, x_eval_body_tco, x_argrun({ .p = p_body }));
}

#endif /* !STUB_X_EVAL && !X_EVAL_OWN -- evaluator engine */

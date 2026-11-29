#ifndef X_TCO_H
#define X_TCO_H

/**
 * @file x-tco.h
 * @brief The environment save and restore around a tail call.
 *
 * A procedure call and eval-with-env push the environment they are leaving
 * onto the save-stack before making another one current; the trampoline,
 * or x_eval_body_tco's early exits, put it back.  The environment is a
 * value, so each is one pointer.
 *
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

#include "x-obj.h"

/** Push the current environment onto the save-stack and return it. */
x_obj_t *x_tco_env_save(x_obj_t *p_base);

/** Make @p p_env the current environment.  Does NOT pop the save-stack;
 *  a caller that took the environment from the save-stack top pops it
 *  separately. */
void x_tco_restore(x_obj_t *p_base, x_obj_t *p_env);

/** Pop the save-stack and return the environment its top held.  Does NOT
 *  make it current. */
x_obj_t *x_tco_env_pop(x_obj_t *p_base);

/** Hand a body's tail to the trampoline: @p p_expr to tco-expr, and
 *  @p p_env to tco-env unless one is set; a nil tail makes @p p_env
 *  current at once. */
void x_tco_defer(x_obj_t *p_base, x_obj_t *p_expr, x_obj_t *p_env);

/** Enter a body in its environment: a body of one form is handed to the
 *  trampoline with the save-stack left alone, any other has the caller's
 *  environment pushed and goes through the eval-body-tco slot. */
x_obj_t *x_tco_enter(x_obj_t *p_base, x_obj_t *p_body, x_obj_t *p_env);

#endif /* X_TCO_H */

#ifndef X_ENV_H
#define X_ENV_H

/**
 * @file x-env.h
 * @brief Environments -- first-class values the evaluator binds and looks
 *        up in.
 *
 * An environment is one pair, @c (bindings . parent).  The root's parent
 * is nil and its bindings are a tree (x-alist.c's BST, for the size of a
 * loaded library); every other environment's bindings are an alist of
 * @c (name . value) cells and its parent is the environment it was made
 * in.  A procedure call makes a child of the closure's environment; an
 * operative body runs in a child of its static environment and receives
 * the caller's environment as a value; `def` binds in the current
 * environment; `eval` with an environment makes that one current.  That
 * is the whole of scope, and these four operations are all of it.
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

/** @name The pair
 *  @{ */
#define x_env_bindings(E)		x_firstobj(E)	/**< The alist, or the root's tree. */
#define x_env_parent(E)			x_restobj(E)	/**< The enclosing environment, nil at the root. */
#define x_env_isroot(B,E)		x_obj_isnil((B), x_restobj(E))	/**< A root has no parent. */
/** Keeps its bindings as a tree: a root, and an environment whose spine the
 *  language made with `pair` -- a list pair, where the engine makes its own
 *  frames of structural pairs.  A module's scope is one: its hundreds of
 *  names would otherwise be an alist every root lookup from inside walks. */
#define x_env_istree(B,E)		(x_env_isroot((B), (E)) || ! x_obj_type_isspair(E))
/** @} */

/** Make an empty environment whose parent is @p p_parent (nil for a root). */
x_obj_t *x_env_make(x_obj_t *p_base, x_obj_t *p_parent);

/** The @c (name . value) cell binding a symbol in an environment or an
 *  ancestor, or NULL when no environment on the chain binds it.  Names are
 *  found by identity; a symbol interned in another base stands for this
 *  base's own symbol of its spelling.  Argument run: (env, symbol). */
x_obj_t *x_env_lookup(x_obj_t *p_base, x_obj_t *p_args);

/** Bind a symbol to a value in an environment itself: an existing binding
 *  there is updated in place, otherwise one is added.  Never touches a
 *  parent.  Returns the value.  Argument run: (env, symbol, value). */
x_obj_t *x_env_bind(x_obj_t *p_base, x_obj_t *p_args);

/** Make a child of an environment with parameters bound to values: the
 *  environment a procedure body or an operative body runs in.  Argument
 *  vector: (parent, params, values, callee): a callee is the first value
 *  and makes the others expressions, evaluated as they are bound. */
x_obj_t *x_env_extend(x_obj_t *p_base, x_obj_t *p_args);

#endif /* X_ENV_H */

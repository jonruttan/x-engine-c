/** @file x-env.c
 *  @brief Environments -- make, look up, bind, and the child a call makes.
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
#include "x-env.h"
#include "x-eval-slots.h"
#include "x-eval.h"
#include "x-heap.h"
#include "x-alist.h"
#include "x-type/list.h"
#include "x-type/symbol.h"

/**
 * Make an empty environment whose parent is @p p_parent.
 *
 * An environment is one pair, @c (bindings . parent).  A nil parent makes
 * a root, whose bindings are kept as a tree; any other environment keeps
 * an alist.  x_eval_make builds the base's root this way; procedure and
 * operative calls make children through x_env_extend; `guard` makes one
 * for its error variable.
 *
 * @param p_base    x_obj_t* -- Base (execution context)
 * @param p_parent  x_obj_t* -- The enclosing environment, or nil for a root
 * @return x_obj_t* -- The new, empty environment
 */
x_obj_t *x_env_make(x_obj_t *p_base, x_obj_t *p_parent)
{
	return x_mkspair(p_base, X_OBJ_FLAG_NONE, NULL, p_parent);
}

/**
 * The base's own symbol spelled like @p p_sym, or NULL.
 *
 * Symbols intern per base, so a symbol read or made in another base is a
 * different object from this base's symbol of the same spelling.  The
 * intern table answers which object this base uses for the spelling.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_sym   x_obj_t* -- A symbol, this base's or another's
 * @return x_obj_t* -- This base's symbol for the spelling, or NULL when
 *                     it has none
 */
static x_obj_t *x_env_own_symbol(x_obj_t *p_base, x_obj_t *p_sym)
{
	/* x_type_symbol_find reads the name through the first argument's
	 * string slot, which a symbol has. */
	x_spair_t args = x_obj_set(NULL, X_OBJ_FLAG_NONE, { p_sym }, { NULL });
	x_obj_t *p_node = x_type_symbol_find(p_base, (x_obj_t *)args);

	return x_obj_isnil(p_base, p_node) ? NULL : x_firstobj(p_node);
}

/**
 * The cell binding @p p_sym in @p p_env or an ancestor.
 *
 * Walks from @p p_env to the root: a frame searches its alist of
 * @c (name . value) cells by symbol identity; the root, and a module's
 * scope (x_env_istree), search their tree, also by identity.  The first
 * hit wins, so a child's binding shadows a parent's.  This is the whole of
 * symbol lookup -- x_type_symbol_eval and `set!` call nothing else.
 *
 * Symbols intern per base, and a name is found by identity, not by
 * spelling: a base's own symbol finds only what was bound under it, so a
 * name the host bound into a child under the host's symbol is not found
 * by the child's symbol of the same spelling.  A FOREIGN symbol -- one
 * interned in another base, as every symbol of a form the host read and
 * evaluates in a child is -- has no identity here, so it stands for this
 * base's own symbol of its spelling, and that is what is looked up.  That
 * is what lets `(base eval B (lit (+ 2 3)))` hand a child the host's `+`
 * and reach the child's binding of its own `+`.  The retry runs only when
 * the identity lookup at the root missed.
 *
 * Under X_PROFILE, each binding compared in an environment with a parent --
 * a frame, or a module's environment -- counts one in the base's
 * profile-env-steps cell.  The root's tree counts its own lookups, in
 * profile-bst-hits and profile-bst-misses, so the walk to the root is what
 * this one cell adds.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Argument run: (env, symbol) -- the
 *                            environment to start from, and the symbol
 * @return x_obj_t* -- The @c (name . value) cell, or NULL when unbound
 */
x_obj_t *x_env_lookup(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_env = x_obj(p_args[0]);
	x_obj_t *p_sym = x_obj(p_args[1]);
	x_obj_t *p_cell, *p_entry, *p_own;
	x_obj_t tree_args[2] = { { .p = NULL }, { .p = NULL } };

	for (; ! x_obj_isnil(p_base, p_env); p_env = x_env_parent(p_env)) {
		if (x_env_istree(p_base, p_env)) {
			tree_args[0].p = x_env_bindings(p_env);
			tree_args[1].p = p_sym;
			p_entry = x_eval_call(p_base, X_SLOT_ALIST_BST_LOOKUP, tree_args);
			if ( ! x_obj_isnil(p_base, p_entry)) {
				return p_entry;
			}
			if ( ! x_env_isroot(p_base, p_env)) {
				continue;
			}

			p_own = x_env_own_symbol(p_base, p_sym);
			if (p_own != NULL && p_own != p_sym) {
				tree_args[1].p = p_own;
				p_entry = x_eval_call(p_base, X_SLOT_ALIST_BST_LOOKUP, tree_args);
				if ( ! x_obj_isnil(p_base, p_entry)) {
					return p_entry;
				}
			}
			continue;
		}

		for (p_cell = x_env_bindings(p_env);
			! x_obj_isnil(p_base, p_cell);
			p_cell = x_restobj(p_cell)) {
#ifdef X_PROFILE
			if (x_base_isset(p_base))
				x_atomint(x_firstobj(x_eval_field_profile_env_steps(p_base)))++;
#endif
			if (x_firstobj(x_firstobj(p_cell)) == p_sym) {
				return x_firstobj(p_cell);
			}
		}
	}

	return NULL;
}

/**
 * Bind @p p_sym to @p p_val in @p p_env itself.
 *
 * A binding the environment already holds is updated in place; otherwise
 * one is added -- to the tree of a root or a module's scope
 * (x_env_istree), or in front of a frame's alist.  A parent's binding of
 * the same name is never
 * touched: it is shadowed, which is what a definition in a child means.
 * `def` is this on the current environment; the C binding doors and
 * `base bind` are this on a root.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Argument run: (env, symbol, value) -- the
 *                            environment to bind in, the symbol, the value
 * @return x_obj_t* -- The value
 *
 * @note The tree insert mutates in place (x_alist_bst_insert), so every
 *       closure whose chain reaches this root sees the new binding at its
 *       next lookup -- a top-level definition made after a closure was
 *       created is visible to it, as it must be.
 */
x_obj_t *x_env_bind(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_env = x_obj(p_args[0]);
	x_obj_t *p_sym = x_obj(p_args[1]);
	x_obj_t *p_val = x_obj(p_args[2]);
	x_obj_t *p_cell, *p_pair;
	x_obj_t tree_args[2] = { { .p = NULL }, { .p = p_sym } };

	if (x_env_istree(p_base, p_env)) {
		tree_args[0].p = x_env_bindings(p_env);
		p_cell = x_eval_call(p_base, X_SLOT_ALIST_BST_LOOKUP, tree_args);
		if ( ! x_obj_isnil(p_base, p_cell)) {
			x_restobj(p_cell) = p_val;
			return p_val;
		}

		p_pair = x_mkspair(p_base, X_OBJ_FLAG_NONE, p_sym, p_val);
		x_env_bindings(p_env) = x_alist_bst_insert(p_base,
			x_env_bindings(p_env), p_pair);

		return p_val;
	}

	for (p_cell = x_env_bindings(p_env);
		! x_obj_isnil(p_base, p_cell);
		p_cell = x_restobj(p_cell)) {
		if (x_firstobj(x_firstobj(p_cell)) == p_sym) {
			x_restobj(x_firstobj(p_cell)) = p_val;
			return p_val;
		}
	}

	p_pair = x_mkspair(p_base, X_OBJ_FLAG_NONE, p_sym, p_val);
	x_env_bindings(p_env) = x_mkspair(p_base, X_OBJ_FLAG_NONE,
		p_pair, x_env_bindings(p_env));

	return p_val;
}

/* The child a call makes is the evaluator's business: unit tests that
 * exercise only the base layer omit it by defining STUB_X_EVAL or
 * X_EVAL_OWN before #including this file, as they omit x-eval.c's engine. */
#if !defined(STUB_X_EVAL) && !defined(X_EVAL_OWN)
/**
 * Make a child environment with parameters bound to values.
 *
 * The environment a procedure body or an operative body runs in: a fresh
 * @c (bindings . parent) pair whose parent is @p p_parent, the closure's
 * or the operative's static environment, and whose bindings are the
 * parameters.  Handles three cases: (1) variadic -- a bare symbol binds to
 * the entire remaining value list, (2) base -- no more params, (3) one
 * parameter to one value, then the rest.
 *
 * @param p_base  x_obj_t* -- Base (execution context)
 * @param p_args  x_obj_t* -- Argument run: (parent, params, values,
 *                            callee) -- the environment the new one is a
 *                            child of, the parameter list (or a single
 *                            symbol for variadic), the value list, and
 *                            the procedure being called or nil
 * @return x_obj_t* -- The new environment
 *
 * @details **The parent is never modified.**  The bindings are new cells
 *          in the new environment; @p p_parent is only pointed at.  Fewer
 *          values than parameters binds the remainder to nil, symmetric
 *          with surplus values, which are ignored once the parameters run
 *          out.
 *
 * @details **A callee makes the values expressions.**  The callee is the
 *          first value, and each expression after it is evaluated in the
 *          current environment as its parameter is bound, so a call's
 *          arguments are never a list of their own.  What no parameter
 *          takes one at a time -- a variadic's remainder, a surplus -- is
 *          evaluated through the eval-list slot.  The bindings are a
 *          chain no evaluation changes, and the environment is made over
 *          it last: a continuation taken in one argument and entered
 *          twice finds no frame to share.
 *
 * @note The variadic case (bare symbol for p_params) binds the ENTIRE
 *       remaining value list, not just one value.  This implements
 *       rest-parameter semantics: @c (fn (a . rest) ...).
 *
 * @see x_env_bind        -- `def`, the same binder one name at a time
 * @see x_eval_body_tco   -- saves/restores env around a body
 */
x_obj_t *x_env_extend(x_obj_t *p_base, x_obj_t *p_args)
{
	x_obj_t *p_parent = x_obj(p_args[0]);
	x_obj_t *p_params = x_obj(p_args[1]);
	x_obj_t *p_vals = x_obj(p_args[2]);
	x_obj_t *p_callee = x_obj(p_args[3]);
	x_obj_t *p_self = p_callee;
	x_obj_t *p_env;
	x_obj_t *p_pair;
	x_obj_t *p_val;
	x_obj_t **pp_spine;
	x_obj_t **p_cell = x_heap_root_slot(p_base);
	x_spair_t root = x_obj_set((x_obj_t *)x_type_pair_obj, X_OBJ_FLAG_NONE,
		{ NULL }, { NULL });

	/* Root the bindings made so far across the evaluations to come. */
	x_heap_root_push(p_cell, root);

	while ( ! x_obj_isnil(p_base, p_params)) {
		/* Variadic: single symbol binds to entire remaining arg list. */
		if (x_obj_type_issymbol(p_base, p_params)) {
			if ( ! x_obj_isnil(p_base, p_callee)) {
				p_vals = x_eval_call_or(p_base, X_SLOT_EVAL_LIST, x_eval_list, x_argrun({ .p = p_vals }));

				if ( ! x_obj_isnil(p_base, p_self)) {
					p_vals = x_mklist(p_base, p_self, p_vals);
				}
			}

			/* Callers self-pass via transient stack pairs (NULL type
			 * slot) at the head of p_vals -- x_callable_apply sites'
			 * stack-built arg lists.  A bare-variadic binding captures
			 * the spine itself, and the binding outlives those frames
			 * (TCO defers the body to the trampoline; apply-path
			 * closures can escape with the env), so materialize every
			 * leading stack pair on the heap.  Heap spines carry
			 * x_type_pair_obj and pass through untouched. */
			for (pp_spine = &p_vals;
				*pp_spine != NULL && x_obj_type(*pp_spine) == NULL;
				pp_spine = &x_restobj(*pp_spine)) {
				*pp_spine = x_mklist(p_base,
					x_firstobj(*pp_spine), x_restobj(*pp_spine));
			}

			p_pair = x_mkspair(p_base, X_OBJ_FLAG_NONE, p_params, p_vals);
			x_firstobj((x_obj_t *)root) = x_mkspair(p_base, X_OBJ_FLAG_NONE,
				p_pair, x_firstobj((x_obj_t *)root));
			p_vals = NULL;

			break;
		}

		/* One parameter to one value; a missing value is nil. */
		if ( ! x_obj_isnil(p_base, p_self)) {
			p_val = p_self;
			p_self = NULL;
		} else if (x_obj_isnil(p_base, p_vals)) {
			p_val = NULL;
		} else if (x_obj_isnil(p_base, p_callee)) {
			p_val = x_firstobj(p_vals);
			p_vals = x_restobj(p_vals);
		} else {
			x_eval_spine_guard(p_base, p_vals);
			p_val = x_eval_call_or(p_base, X_SLOT_EVAL, x_eval, x_argrun({ .p = x_firstobj(p_vals) }));
			p_vals = x_restobj(p_vals);
		}

		p_pair = x_mkspair(p_base, X_OBJ_FLAG_NONE,
			x_firstobj(p_params), p_val);
		x_firstobj((x_obj_t *)root) = x_mkspair(p_base, X_OBJ_FLAG_NONE,
			p_pair, x_firstobj((x_obj_t *)root));

		p_params = x_restobj(p_params);
	}

	/* A call evaluates every argument, taken by a parameter or not. */
	if ( ! x_obj_isnil(p_base, p_callee) && ! x_obj_isnil(p_base, p_vals)) {
		x_eval_call_or(p_base, X_SLOT_EVAL_LIST, x_eval_list, x_argrun({ .p = p_vals }));
	}

	p_env = x_env_make(p_base, p_parent);
	x_env_bindings(p_env) = x_firstobj((x_obj_t *)root);

	x_heap_root_pop(p_cell);

	return p_env;
}

#endif /* !STUB_X_EVAL && !X_EVAL_OWN -- evaluator engine */

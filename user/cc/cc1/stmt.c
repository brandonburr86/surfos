/*
SurfOS C toolchain: cc1's statements
----------------------
File: stmt.c    Date: 11/22/26
----------------------
A function's body into a tree of statements. A block is a list; an if with its else-ifs is a
chain read in a loop, and so is a run of labels and cases before one statement, so the parser
only goes deeper where the source does (and stops at MAX_NEST).

A switch gathers its cases as they are met and sorts them at its end, which finds a value that
occurs twice and lets the generator choose between a chain of compares and a table.
*/

#include "cc1.h"

static struct stmt *statement(struct cc *c);

struct stmt *c1_stmt_new(struct cc *c, int kind) {
    struct stmt *s = c1_talloc(c, sizeof(*s));

    s->kind = kind;
    s->line = c->tok.line;
    return s;
}

/* A ; where one must be; after anything else, on to the next one or to the block's end. */
static void semicolon(struct cc *c) {
    if(c->tok.kind == ';') {
        c1_next(c);
        return;
    }
    c1_expect(c, ';');
    while(c->tok.kind != ';' && c->tok.kind != '}' && c->tok.kind != T_EOF) c1_next(c);
    c1_accept(c, ';');
}

static int starts_declaration(struct cc *c) {
    if(c->tok.kind == K_STATIC_ASSERT) return 1;
    if(!c1_starts_type(c, &c->tok)) return 0;
    return !(c->tok.kind == T_IDENT && c1_peek(c)->kind == ':');        /* a label that is also a type's name */
}

struct stmt *c1_block(struct cc *c) {
    struct stmt *b = c1_stmt_new(c, S_BLOCK), **tail = &b->body, *s;
    int frame = c->frame;

    c1_next(c);
    if(!c1_deeper(c)) return b;
    c1_scope_enter(c);
    while(c->tok.kind != '}' && c->tok.kind != T_EOF) {
        const char *before = c->p;
        int ahead = c->has_ahead;

        s = starts_declaration(c) ? c1_local_declaration(c) : statement(c);
        if(c->p == before && c->has_ahead == ahead && c->tok.kind != '}') c1_next(c);   /* an error that read nothing */
        for(; s; s = s->next) {
            *tail = s;
            tail = &s->next;
        }
    }
    c1_expect(c, '}');
    c1_scope_leave(c);
    c->nest--;
    c->frame = frame;                           /* the next block's objects go where this one's were */
    return b;
}

/* A statement that is another's body. */
static struct stmt *substatement(struct cc *c) {
    struct stmt *s;

    if(!c1_deeper(c)) return c1_stmt_new(c, S_NOP);
    if(starts_declaration(c)) {
        c1_error(c, "a declaration where a statement is needed: put it in braces");
        s = c1_local_declaration(c);
        if(!s) s = c1_stmt_new(c, S_NOP);
    }
    else s = statement(c);
    c->nest--;
    return s;
}

static struct node *condition(struct cc *c) {
    struct node *e;

    c1_expect(c, '(');
    e = c1_cond_value(c, c1_expr(c));
    c1_expect(c, ')');
    return e;
}

static struct label *label_of(struct cc *c, struct ident *id) {
    struct label *l = id->label;

    if(!l) {
        l = c1_talloc(c, sizeof(*l));
        l->id = id;
        l->lab = c1_new_label(c);
        l->line = c->tok.line;
        l->next = c->labels;
        c->labels = l;
        id->label = l;
    }
    return l;
}

/* Merge sort of a switch's cases by value: the order must not be the host's qsort's. */
static struct swcase *sort_cases(struct swcase *list, int n) {
    struct swcase *a, *b, *p, *first = NULL, **tail = &first;
    int half = n / 2, i;

    if(n < 2) return list;
    for(p = list, i = 1; i < half; i++) p = p->next;
    b = p->next;
    p->next = NULL;
    a = sort_cases(list, half);                 /* as deep as log2 of the count */
    b = sort_cases(b, n - half);
    while(a && b) {
        if(a->val <= b->val) { *tail = a; tail = &a->next; a = a->next; }
        else { *tail = b; tail = &b->next; b = b->next; }
    }
    *tail = a ? a : b;
    return first;
}

static struct stmt *switch_stmt(struct cc *c) {
    struct stmt *s = c1_stmt_new(c, S_SWITCH), *outer = c->cur_switch;
    struct swcase *k;

    c1_next(c);
    c1_expect(c, '(');
    s->e = c1_rvalue(c, c1_expr(c));
    c1_expect(c, ')');
    if(s->e->op != N_ERR) {
        if(!c1_is_int(s->e->ty)) {
            c1_error(c, "a switch needs an integer");
            s->e = c->err;
        }
        else s->e = c1_cast(c, c1_promote(c, s->e->ty), s->e, 0);
    }
    c->cur_switch = s;
    c->switch_depth++;
    s->body = substatement(c);
    c->switch_depth--;
    c->cur_switch = outer;
    s->cases = sort_cases(s->cases, s->ncases);
    for(k = s->cases; k && k->next; k = k->next)
        if(k->val == k->next->val) c1_error_at(c, k->next->line, "this case's value occurs twice in the switch");
    return s;
}

static struct stmt *statement(struct cc *c) {
    struct stmt *s, *first = NULL, **tail = &first, *block;
    struct swcase *k;
    struct type *ret;
    i64 v;

    /* the labels and cases in front of the statement, however many */
    for(;;) {
        if(c->tok.kind == K_CASE || c->tok.kind == K_DEFAULT) {
            int is_case = c->tok.kind == K_CASE;

            s = c1_stmt_new(c, is_case ? S_CASE : S_DEFAULT);
            c1_next(c);
            v = 0;
            if(is_case) c1_const_int(c, &v);
            c1_expect(c, ':');
            if(!c->cur_switch) c1_error(c, "'%s' outside any switch", is_case ? "case" : "default");
            else {
                s->lab = c1_new_label(c);
                if(!is_case) {
                    if(c->cur_switch->has_default) c1_error(c, "a second 'default' in the switch");
                    c->cur_switch->has_default = 1;
                    c->cur_switch->lab = s->lab;
                }
                else if(c->cur_switch->e->op != N_ERR) {
                    k = c1_talloc(c, sizeof(*k));
                    k->val = c1_wrap(c->cur_switch->e->ty, v);
                    k->lab = s->lab;
                    k->line = s->line;
                    k->next = c->cur_switch->cases;
                    c->cur_switch->cases = k;
                    c->cur_switch->ncases++;
                }
            }
        }
        else if(c->tok.kind == T_IDENT && c1_peek(c)->kind == ':') {
            s = c1_stmt_new(c, S_LABEL);
            s->label = label_of(c, c->tok.id);
            if(s->label->defined) c1_error(c, "the label '%s' is defined twice", c->tok.id->name);
            s->label->defined = 1;
            c1_next(c);
            c1_next(c);
        }
        else break;
        *tail = s;
        tail = &s->next;
    }
    if(first && c->tok.kind == '}') s = c1_stmt_new(c, S_NOP);  /* a label at a block's end */
    else switch(c->tok.kind) {
    case '{':
        s = c1_block(c);
        break;
    case ';':
        s = c1_stmt_new(c, S_NOP);
        c1_next(c);
        break;
    case K_IF: {
        struct stmt **link = &s;

        /* if ... else if ... else if ...: one chain, however long */
        for(;;) {
            struct stmt *i = c1_stmt_new(c, S_IF);

            c1_next(c);
            i->e = condition(c);
            i->body = substatement(c);
            *link = i;
            if(!c1_accept(c, K_ELSE)) break;
            if(c->tok.kind == K_IF) {
                link = &i->els;
                continue;
            }
            i->els = substatement(c);
            break;
        }
        break;
    }
    case K_WHILE:
        s = c1_stmt_new(c, S_WHILE);
        c1_next(c);
        s->e = condition(c);
        c->loop_depth++;
        s->body = substatement(c);
        c->loop_depth--;
        break;
    case K_DO:
        s = c1_stmt_new(c, S_DO);
        c1_next(c);
        c->loop_depth++;
        s->body = substatement(c);
        c->loop_depth--;
        if(c->tok.kind != K_WHILE) c1_error(c, "'while' is needed after the body of a 'do'");
        else c1_next(c);
        s->e = condition(c);
        semicolon(c);
        break;
    case K_FOR: {
        int frame = c->frame;

        s = c1_stmt_new(c, S_FOR);
        c1_next(c);
        c1_expect(c, '(');
        c1_scope_enter(c);                      /* a declaration in the for is the loop's own */
        if(starts_declaration(c)) s->first = c1_local_declaration(c);
        else {
            if(c->tok.kind != ';') {
                s->first = c1_stmt_new(c, S_EXPR);
                s->first->e = c1_rvalue(c, c1_expr(c));
            }
            semicolon(c);
        }
        if(c->tok.kind != ';') s->e = c1_cond_value(c, c1_expr(c));
        semicolon(c);
        if(c->tok.kind != ')') s->e2 = c1_rvalue(c, c1_expr(c));
        c1_expect(c, ')');
        c->loop_depth++;
        s->body = substatement(c);
        c->loop_depth--;
        c1_scope_leave(c);
        c->frame = frame;
        break;
    }
    case K_SWITCH:
        s = switch_stmt(c);
        break;
    case K_BREAK:
        s = c1_stmt_new(c, S_BREAK);
        if(!c->loop_depth && !c->switch_depth) c1_error(c, "'break' outside any loop or switch");
        c1_next(c);
        semicolon(c);
        break;
    case K_CONTINUE:
        s = c1_stmt_new(c, S_CONTINUE);
        if(!c->loop_depth) c1_error(c, "'continue' outside any loop");
        c1_next(c);
        semicolon(c);
        break;
    case K_GOTO:
        s = c1_stmt_new(c, S_GOTO);
        c1_next(c);
        if(c->tok.kind != T_IDENT) c1_error(c, "a label's name is needed after 'goto'");
        else {
            s->label = label_of(c, c->tok.id);
            s->label->used = 1;
            c1_next(c);
        }
        semicolon(c);
        break;
    case K_RETURN:
        s = c1_stmt_new(c, S_RETURN);
        c1_next(c);
        ret = c->fn->ty->base;
        if(c->tok.kind != ';') {
            s->e = c1_rvalue(c, c1_expr(c));
            if(ret->kind == TY_VOID) {
                if(s->e->op != N_ERR && s->e->ty->kind != TY_VOID) c1_error(c, "a value is returned from a function that returns void");
            }
            else {
                s->e = c1_convert_assign(c, c1_unqual(c, ret), s->e, "the return");
                c->returns_value = 1;
            }
        }
        else if(ret->kind != TY_VOID) c1_warn(c, "'return' with no value in a function that returns one");
        semicolon(c);
        break;
    case K_ASM:
        c1_error(c, "inline assembly is not supported");
        c->stop = 1;
        s = c1_stmt_new(c, S_NOP);
        break;
    case K_ELSE:
        c1_error(c, "'else' without an 'if'");
        c1_next(c);
        s = c1_stmt_new(c, S_NOP);
        break;
    default:
        s = c1_stmt_new(c, S_EXPR);
        s->e = c1_rvalue(c, c1_expr(c));
        semicolon(c);
        break;
    }
    if(!first) return s;
    *tail = s;
    block = c1_stmt_new(c, S_BLOCK);            /* the labels and their statement as one */
    block->body = first;
    block->line = first->line;
    return block;
}

/* kept expectation: structures and unions */
struct point { int x, y; };
struct box { struct point a, b; char name[9]; double w; };
union cell { int i; float f; char c[6]; };
struct list { int v; struct list *next; };
int get(struct box *b) { return b->a.x + b->b.y + b->name[3]; }
void set(struct box *b, struct point p) { b->a = p; b->b = b->a; b->w = p.x; }
struct point make(int x, int y) { struct point p = { x, y }; return p; }
struct box copy(struct box *b) { struct box r = *b; r.name[0] = 0; return r; }
int sum(struct point p, struct point q) { return p.x + q.y; }
int through(void) { struct point p = make(1, 2); return sum(p, make(3, 4)) + make(5, 6).y; }
int cell(union cell *c) { c->f = 1.5f; return c->i + c->c[5]; }
int walk(struct list *l) { int n = 0; while(l) { n += l->v; l = l->next; } return n; }
int local(void) {
    struct box b = { { 1, 2 }, { 3, 4 }, "name", 0.5 };
    struct point pts[3] = { { 1, 2 }, [2] = { 5, 6 } };
    union cell c = { .f = 2.0f };

    return get(&b) + pts[2].y + c.i;
}

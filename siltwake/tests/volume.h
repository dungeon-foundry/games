// Signed water minus lava kept outside the grid. The discharge tests
// count the actual drops separately.
static int heldLiquid(const Game *g) {
    int held=0;
    for (int i=0;i<g->count;i++) {
        Piece p=g->pieces[i];
        int n=p.kind==BUCKET ? p.state : p.kind==GATE && !p.state ? GRID*GRID : 0;
        for (int j=0;j<n;j++) {
            int m=g->contents[i].cell[j];
            held+=(m==WATER)-(m==LAVA);
        }
    }
    return held;
}

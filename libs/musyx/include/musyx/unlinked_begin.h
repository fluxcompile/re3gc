// Opens a run of functions the game's link strips. With MUSY_LINKED_ONLY they are still
// compiled but get no extab/extabindex entry, so each object's exception tables hold the same
// entries as the game's. Close the run with musyx/unlinked_end.h. No include guard: this is
// included once per run.
#ifdef MUSY_LINKED_ONLY
#pragma exceptions off
#endif

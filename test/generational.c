// Exercise the interpreter's real allocation and root handling without bytecode.
#include <stdint.h>
#define main aquario_main
#include "../aquario.c"
#undef main

static int aligned_cell(Cell cell)
{
  return CELL_P(cell) && (uintptr_t)cell % sizeof(Cell) == 0;
}

int main(int argc, char **argv)
{
  if (argc != 2)
    return 1;
  heap_size = atoi(argv[1]) * 1024;
  set_gc("gen");
  init();

  // A variable-length allocation must not misalign the following pair.
  push_arg(string_cell("abc"));
  push_arg((Cell)AQ_NIL);
  Cell pair = pair_cell(&STACK_TOP_NEXT, &STACK_TOP);
  pop_arg();
  pop_arg();
  push_arg(pair);
  for (int i = 0; i < 32; ++i)
  {
    if (!aligned_cell(STACK_TOP) || !PAIR_P(STACK_TOP) ||
        !aligned_cell(CAR(STACK_TOP)) ||
        strcmp(STR_VALUE(CAR(STACK_TOP)), "abc") != 0)
      return 2;
    gc_start();
  }

  // Keep the original pair alive while batches of temporary objects
  // survive promotion and then become garbage, triggering major GCs.
  if (heap_size == 16 * 1024)
  {
    for (int batch = 0; batch < 40; ++batch)
    {
      for (int i = 0; i < 20; ++i)
        push_arg(char_cell('x'));
      for (int i = 0; i < 16; ++i)
        gc_start();
      for (int i = 0; i < 20; ++i)
      {
        Cell c = pop_arg();
        if (!aligned_cell(c) || CHAR_VALUE(c) != 'x')
          return 3;
      }
      if (!PAIR_P(STACK_TOP) || strcmp(STR_VALUE(CAR(STACK_TOP)), "abc") != 0)
        return 4;
    }
  }
  pop_arg();
  term();
  return 0;
}

import ifj26.*

def f(a: Int): Unit =
  val x = a
  x + 1

def g(a: Int): Unit =
  return a + 1

def h(a: Int): Unit =
  if a < 0 then
    return
  else
    val y = 1

@main
def main(): Unit =
  val ok = 0

import ifj26.*

def f(a: Int): Double =
  if a < 0 then
    return 0
  else
    return a

def g(a: Int): Int =
  if a < 0 then
    return 0
  else if a == 0 then
    return 1
  else
    return a

@main
def main(): Unit =
  val ok = 0

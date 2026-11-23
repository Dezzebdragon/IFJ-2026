import ifj26.*

def f() =
  ()

def g(a: Int): Int | Unit =
  if a < 0 then
    return ()
  else
    return a

@main
def main(): Unit =
  val u = ()
  val m = readIntMaybe()
  val e = u == ()

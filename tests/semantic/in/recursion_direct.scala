import ifj26.*

def fact(n: Int): Int =
  if n < 2 then
    return 1
  else
    return n * fact(n - 1)

@main
def main(): Unit =
  val r = fact(5)

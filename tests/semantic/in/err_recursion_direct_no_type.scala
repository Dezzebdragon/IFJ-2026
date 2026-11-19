import ifj26.*

def fact(n: Int) =
  if n < 2 then
    1
  else
    n * fact(n - 1)

@main
def main(): Unit =
  val r = fact(5)

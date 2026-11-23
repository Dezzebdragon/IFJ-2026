import ifj26.*

def absval(x: Int): Int =
  return if x > 0 then x else 0 - x

@main def main(): Unit =
  val r = absval(-3)
  print(r)
  print("\n")

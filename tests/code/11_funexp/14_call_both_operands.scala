import ifj26.*

def inc(x: Int): Int = x + 1

@main def main(): Unit =
  val r = inc(1) * inc(2)
  print(r)
  print("\n")

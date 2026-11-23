import ifj26.*

def inc(x: Int): Int = x + 1

@main def main(): Unit =
  val r = inc(inc(inc(0)))
  print(r)
  print("\n")

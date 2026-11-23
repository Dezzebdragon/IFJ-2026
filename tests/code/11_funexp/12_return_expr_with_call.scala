import ifj26.*

def inc(x: Int): Int = x + 1

def f(x: Int): Int =
  return inc(x) * 2

@main def main(): Unit =
  val r = f(1)
  print(r)
  print("\n")

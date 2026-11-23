import ifj26.*

def f(a: Int, s: String, d: Double): Unit =
  print(a)
  print(s)
  print(d)
  print("\n")

@main def main(): Unit =
  f(1, "x", 2.5)

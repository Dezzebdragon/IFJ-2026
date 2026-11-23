import ifj26.*

def p(x: Int): Int =
  print(x)
  x

def add(a: Int, b: Int): Int = a + b

@main def main(): Unit =
  val r = add(p(1), p(2))
  print(r)
  print("\n")

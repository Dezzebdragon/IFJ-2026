import ifj26.*

def sign(x: Int): Int = if x < 0 then -1 else 1

@main def main(): Unit =
  val r = sign(-5)
  print(r)
  print("\n")

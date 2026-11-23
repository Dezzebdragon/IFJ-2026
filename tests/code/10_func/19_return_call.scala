import ifj26.*

def g(): Int = 3

def f(): Int =
  return g()

@main def main(): Unit =
  val r = f()
  print(r)
  print("\n")

import ifj26.*

def seven(): Int = 7

def f(): Int = seven()

@main def main(): Unit =
  val r = f()
  print(r)
  print("\n")

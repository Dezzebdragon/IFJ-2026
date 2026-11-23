import ifj26.*

def f(x: Int): Unit =
  if x > 0 then
    print("p")
  else
    print("n")

@main def main(): Unit =
  f(1)
  f(-1)
  print("\n")

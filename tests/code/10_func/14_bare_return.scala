import ifj26.*

def f(x: Int): Unit =
  if x > 0 then
    return
  print("not positive\n")

@main def main(): Unit =
  f(1)
  f(-1)

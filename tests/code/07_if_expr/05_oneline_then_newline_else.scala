import ifj26.*

@main def main(): Unit =
  val x = -4
  val r = if x < 0 then 0 - x else
    x
  print(r)
  print("\n")

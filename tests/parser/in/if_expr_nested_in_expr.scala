import ifj26.*

@main def main(): Unit =
  val a = 1
  val b = 1 + (if a < 0 then 2 else 3)
  print(if a < 0 then 4 else 5)

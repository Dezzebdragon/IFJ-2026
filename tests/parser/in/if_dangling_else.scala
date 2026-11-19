import ifj26.*

@main def main(): Unit =
  val a = 1
  if a < 1 then if a < 2 then print(1)
  if a < 3 then if a < 4 then print(2) else print(3)
  if a < 5 then if a < 6 then print(4) else print(5) else print(6)

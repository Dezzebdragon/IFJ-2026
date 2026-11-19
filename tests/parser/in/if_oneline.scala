import ifj26.*

@main def main(): Unit =
  val a = 1
  if a < 0 then print(1) else print(2)
  if a < 0 then print(3); print(4)
  if a < 0 then print(5)
  else print(6)

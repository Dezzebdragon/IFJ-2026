import ifj26.*

@main def main(): Unit =
  val a = 1
  for
    i <- 0 until a
    if i != 3
    if i < 8
  do
    print(i)

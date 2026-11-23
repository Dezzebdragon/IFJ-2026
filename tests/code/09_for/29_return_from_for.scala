import ifj26.*

def firstSquareOver(n: Int): Int =
  for i <- 1 to 100 do
    if i * i > n then
      return i
  return 0

@main def main(): Unit =
  val r = firstSquareOver(10)
  print(r)
  print("\n")

import ifj26.*

@main def main(): Unit =
  val x = 5
  for i <- 1 to 2 do
    val x = i * 10
    print(x)
  print(x)
  print("\n")

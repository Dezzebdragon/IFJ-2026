import ifj26.*

@main def main(): Unit =
  for
    i <- 0 until 6
    if i != 2
  do
    print(i)
  print("\n")

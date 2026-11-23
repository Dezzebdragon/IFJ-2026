import ifj26.*

@main def main(): Unit =
  for i <- 1 to 9 if i != 5 if i < 8 do
    print(i)
  print("\n")

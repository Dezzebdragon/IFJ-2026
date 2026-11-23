import ifj26.*

@main def main(): Unit =
  for
    i <- 1 to 9 by 2
    if i != 5
    if i < 9
  do
    print(i)
  print("\n")

import ifj26.*

def inc(x: Int): Int = x + 1

@main def main(): Unit =
  for i <- 1 to inc(2) do
    print(i)
  print("\n")

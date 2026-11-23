import ifj26.*

@main def main(): Unit =
  var total = 0
  for i <- 1 to 3 do
    total = total + i * i
  print(total)
  print("\n")
